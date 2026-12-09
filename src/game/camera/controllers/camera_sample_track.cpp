#if defined(__i386__)
#include "game/camera/controllers/cubiccameramover.h"
#include "game/math/scalar/integer_conversion_x87.h"
#include "game/camera/controllers/camera_pose_block.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::sweep23 {
void NFS_STDCALL Lerp2_653530(float*, const float*, const float*, float);
void NFS_STDCALL Lerp3_653570(float*, const float*, const float*, float);
void NFS_STDCALL Lerp4_6535c0(float*, const float*, const float*, float);
}
namespace nfs::camera {

// Both words belong to the original caller. The rounded coordinate replaces
// time in its actual formal cell; result remains unread until the copy/call.
struct __attribute__((may_alias)) CameraSampleArguments {
    void* volatile result;
    volatile float time;
};
struct CameraSampleLocation {
    int frame;
    unsigned count;
};
static_assert(sizeof(CameraSampleArguments) == 8);
static_assert(offsetof(CameraSampleArguments, time) == 4);

namespace {

// Count precedes the rate read and publication into the actual time cell.
// _ftol consumes the unrounded ST0, not the rounded cell it leaves behind.
__attribute__((naked, noinline, noipa))
void MapSampleTime(const CubicCameraSampleTable*, const CameraSampleArguments*,
                   CameraSampleLocation*) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "pushl %%esi\n\t.cfi_offset 6,-12\n\t"
        "pushl %%edi\n\t.cfi_offset 7,-16\n\t"
        "pushl %%ebx\n\t.cfi_offset 3,-20\n\t"
        "movl 8(%%ebp),%%esi\n\tmovl 12(%%ebp),%%edx\n\t"
        "movl 16(%%ebp),%%ebx\n\t"
        "flds 4(%%edx)\n\tfsubs 4(%%esi)\n\t"
        "movl (%%esi),%%edi\n\tfmuls 12(%%esi)\n\t"
        "fsts 4(%%edx)\n\tcall %c[truncate]\n\t"
        "movl %%eax,(%%ebx)\n\tmovl %%edi,4(%%ebx)\n\t"
        "popl %%ebx\n\t.cfi_restore 3\n\t"
        "popl %%edi\n\t.cfi_restore 7\n\t"
        "popl %%esi\n\t.cfi_restore 6\n\t"
        "leave\n\t.cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret"
        : : [truncate] "i"(&::nfs::math::TruncateX87ToInt64) : "memory");
}

// Native blend packet: fraction is rounded into pending word1, the two
// frames become words2/3, then the actual result formal is finally read.
// EBP keeps every incoming operand independent of the pending stack depth.
template <unsigned Stride, auto Blend, bool EarlyReceiver = false>
__attribute__((naked, noinline, noipa))
void BlendInterior(const CubicCameraSampleTable*, const CameraSampleArguments*, int) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "pushl %%esi\n\t.cfi_offset 6,-12\n\t"
        "pushl %%edi\n\t.cfi_offset 7,-16\n\t"
        "pushl %%ebx\n\t.cfi_offset 3,-20\n\t"
        "movl 8(%%ebp),%%esi\n\tmovl 12(%%ebp),%%ebx\n\t"
        "movl 16(%%ebp),%%ecx\n\tfildl 16(%%ebp)\n\t"
        "fcoms 4(%%ebx)\n\tfnstsw %%ax\n\ttestb $0x41,%%ah\n\t"
        "jne 1f\n\tfsubs %[one]\n\t1:\n\t"
        "flds 4(%%ebx)\n\tmovl 16(%%esi),%%edx\n\t"
        ".if %c[stride] == 16\n\tshll $4,%%ecx\n\t"
        ".elseif %c[stride] == 176\n\timull $176,%%ecx,%%ecx\n\t.endif\n\t"
        ".if %c[stride] == 8\n\tpushl %%ecx\n\tfsub %%st(1),%%st\n\t"
        "leal (%%edx,%%ecx,8),%%eax\n\t"
        ".else\n\tfsub %%st(1),%%st\n\tpushl %%ecx\n\t"
        "leal (%%edx,%%ecx),%%eax\n\t.endif\n\t"
        ".if %c[early]\n\tmovl %%esi,%%ecx\n\t.endif\n\t"
        "fstps (%%esp)\n\tpushl %%eax\n\t"
        "addl $%c[stride],%%eax\n\tpushl %%eax\n\tfstp %%st(0)\n\t"
        "movl (%%ebx),%%eax\n\tpushl %%eax\n\t"
        ".if !%c[early]\n\tmovl %%esi,%%ecx\n\t.endif\n\t"
        "call %c[blend]\n\t"
        "popl %%ebx\n\t.cfi_restore 3\n\t"
        "popl %%edi\n\t.cfi_restore 7\n\t"
        "popl %%esi\n\t.cfi_restore 6\n\t"
        "leave\n\t.cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret"
        : : [stride] "i"(Stride), [early] "i"(EarlyReceiver),
            [one] "m"(::nfs::copy::sharedUnitAndBaseInterface.unity),
            [blend] "i"(Blend) : "memory");
}

// Each source word is read after the preceding store. The first source read
// precedes even the result-cell read, including when that cell aliases data.
template <unsigned Words>
void CopyVectorEndpoint(const CameraSampleArguments& arguments, const void* frame) {
    asm volatile(
        "movl (%%esi),%%eax\n\tmovl (%%edi),%%edx\n\tmovl %%eax,(%%edx)\n\t"
        "movl 4(%%esi),%%eax\n\tmovl %%eax,4(%%edx)\n\t"
        ".if %c[words] == 4\n\t"
        "movl 8(%%esi),%%eax\n\tmovl %%eax,8(%%edx)\n\t"
        "movl 12(%%esi),%%eax\n\tmovl %%eax,12(%%edx)\n\t.endif"
        : : "S"(frame), "D"(&arguments), [words] "i"(Words)
        : "eax", "edx", "memory");
}

void CopyPoseEndpoint(const CameraSampleArguments& arguments, const void* frame) {
    void* result;
    unsigned words = 44;
    asm volatile("movl %[result],%%edi\n\trep movsl"
                 : "=&D"(result), "+S"(frame), "+c"(words)
                 : [result] "m"(arguments.result) : "memory");
}

__attribute__((noinline, noipa))
void SamplePair(const CubicCameraSampleTable* table, const CameraSampleArguments* args) {
    table->SampleVector2(*args);
}
__attribute__((noinline, noipa))
void SampleTriple(const CubicCameraSampleTable* table, const CameraSampleArguments* args) {
    table->SampleVector3(*args);
}
__attribute__((noinline, noipa))
void SampleQuad(const CubicCameraSampleTable* table, const CameraSampleArguments* args) {
    table->SampleVector4(*args);
}
__attribute__((noinline, noipa))
void SamplePoseRecord(const CubicCameraSampleTable* table, const CameraSampleArguments* args) {
    table->SamplePose(*args);
}
}  // namespace

CameraSampleLocation CubicCameraSampleTable::Locate(const CameraSampleArguments& args) const {
    CameraSampleLocation location;
    MapSampleTime(this, &args, &location);
    return location;
}

const void* CubicCameraSampleTable::Frame(unsigned index, unsigned stride) const {
    const auto* fields = static_cast<const volatile CubicCameraSampleTable*>(this);
    return reinterpret_cast<const void*>(reinterpret_cast<unsigned>(fields->data) + index * stride);
}

bool CubicCameraSampleTable::CopyEndpoint(const CameraSampleArguments& args,
                                         const CameraSampleLocation& location,
                                         unsigned stride, unsigned words) const {
    const unsigned last = location.count - 1u;
    unsigned index;
    if (location.frame < 0) {
        index = 0;
    } else if (location.frame >= static_cast<int>(last)) {
        index = last;
    } else {
        return false;
    }
    const void* frame = Frame(index, stride);
    if (words == 44) CopyPoseEndpoint(args, frame);
    else if (words == 2) CopyVectorEndpoint<2>(args, frame);
    else CopyVectorEndpoint<4>(args, frame);
    return true;
}

void CubicCameraSampleTable::SampleVector2(const CameraSampleArguments& args) const {
    const CameraSampleLocation location = Locate(args);
    if (!CopyEndpoint(args, location, 8, 2))
        BlendInterior<8, &::nfs::sweep23::Lerp2_653530, true>(this, &args, location.frame);
}
void CubicCameraSampleTable::SampleVector3(const CameraSampleArguments& args) const {
    const CameraSampleLocation location = Locate(args);
    if (!CopyEndpoint(args, location, 16, 4))
        BlendInterior<16, &::nfs::sweep23::Lerp3_653570>(this, &args, location.frame);
}
void CubicCameraSampleTable::SampleVector4(const CameraSampleArguments& args) const {
    const CameraSampleLocation location = Locate(args);
    if (!CopyEndpoint(args, location, 16, 4))
        BlendInterior<16, &::nfs::sweep23::Lerp4_6535c0>(this, &args, location.frame);
}
void CubicCameraSampleTable::SamplePose(const CameraSampleArguments& args) const {
    const CameraSampleLocation location = Locate(args);
    if (!CopyEndpoint(args, location, 176, 44))
        BlendInterior<sizeof(CameraPoseBlock), &BlendCameraPoseBlock, true>(this, &args, location.frame);
}

// The LEA is taken before any private packet. Never substitute local copies
// of result/time: writes to time and late reads of result are native behavior.
#define SAMPLE_FRONT(name, method) \
__attribute__((naked, noinline, noipa)) \
void NFS_THISCALL CubicCameraSampleTable::name(void*, void*, float) { \
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t" \
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %c[callee]\n\t" \
        "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8" \
        : : [callee] "i"(&method) : "memory"); \
}
SAMPLE_FRONT(ReadVector2, SamplePair)
SAMPLE_FRONT(ReadVector3, SampleTriple)
SAMPLE_FRONT(ReadVector4, SampleQuad)
SAMPLE_FRONT(ReadPose, SamplePoseRecord)
#undef SAMPLE_FRONT

}  // namespace nfs::camera

NFS_BIND_CODE(0x0046f4a0, nfs::camera::CubicCameraSampleTable::ReadVector2);
NFS_DIAGNOSTIC_CODE(0x0046f4a0, nfs::camera::CubicCameraSampleTable::ReadVector2);
NFS_BIND_CODE(0x0046f540, nfs::camera::CubicCameraSampleTable::ReadVector3);
NFS_DIAGNOSTIC_CODE(0x0046f540, nfs::camera::CubicCameraSampleTable::ReadVector3);
NFS_BIND_CODE(0x0046f020, nfs::camera::CubicCameraSampleTable::ReadVector4);
NFS_DIAGNOSTIC_CODE(0x0046f020, nfs::camera::CubicCameraSampleTable::ReadVector4);
NFS_BIND_CODE(0x0046f2b0, nfs::camera::CubicCameraSampleTable::ReadPose);
NFS_DIAGNOSTIC_CODE(0x0046f2b0, nfs::camera::CubicCameraSampleTable::ReadPose);

#endif
