#if defined(__i386__)
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/view_state_publication_gate.h"
// 0x004700D0: publish the frame, derived eye/target and frame deltas.
// Two stack words, thiscall, RET 8. Numeric blocks retain the original x87
// operation order and raw publications; the reciprocal stays live across
// _ftol. These local buffers model data layout, not the old compiler frame.
#include "core/fill.h"
#include "game/math/scalar/integer_conversion_x87.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/math/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {
namespace {
template<class T> inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(self) + offset);
}
template<class T> inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
// Original B-relative data: z +18, w +1C, scalar +2C, fixed +30,
// transpose +70. Only words written before their reads are used.
struct alignas(16) FrameScratch {
    unsigned reserved00[6];
    unsigned z, w;
    unsigned reserved20[3];
    unsigned scalar;
    float fixed[16];
    float work[16];
};
static_assert(__builtin_offsetof(FrameScratch, fixed) == 0x30);
static_assert(__builtin_offsetof(FrameScratch, work) == 0x70);
}  // namespace

void NFS_THISCALL PublishFrameDeltas_4700d0(void* self, const void* frame,
                                         float step) {
    if (Global<const volatile unsigned>(NFS_AT(viewStatePublicationGate)) != 0) return;

    // Read the true incoming step word before REP, then publish it raw.
    unsigned stepWord;
    __asm__ volatile("movl %1, %0" : "=r"(stepWord) : "m"(step) : "memory");
    ::nfs::CopyWords(&At<unsigned char>(self, 0xe0), self, 0x38);
    __asm__ volatile("movl %1, 0x2a4(%0)" :: "r"(self), "r"(stepWord) : "memory");

    FrameScratch scratch;
    void* object = self;
    FrameScratch* slots = &scratch;
    if (Global<const volatile unsigned>(NFS_AT(bss_00911190)) != 0 &&
        Global<const volatile unsigned>(NFS_AT(bss_00926120)) == 0) {
        if (Global<const volatile unsigned>(NFS_AT(bss_00911234)) == 0)
            Global<volatile unsigned>(NFS_AT(bss_00911234)) = 1;
        ::nfs::CopyWords(scratch.fixed,
                        reinterpret_cast<const void*>(NFS_AT(bss_00911190, 0x10)), 0x10);
        // The final Z store follows PUSH source, as in 47016D..47018C.
        // CopyMatrix's mutable outgoing source slot cannot alias `frame`.
        __asm__ volatile(
            "flds 0x60(%%esi)\n\t"
            "fmuls " NFS_ASM_AT(earlySharedFloat0p01, +0x0, 0x00890dc4) "\n\t"
            "fstps 0x60(%%esi)\n\t"
            "flds 0x64(%%esi)\n\t"
            "fmuls " NFS_ASM_AT(earlySharedFloat0p01, +0x0, 0x00890dc4) "\n\t"
            "fstps 0x64(%%esi)\n\t"
            "flds 0x68(%%esi)\n\t"
            "fmuls " NFS_ASM_AT(earlySharedFloat0p01, +0x0, 0x00890dc4) "\n\t"
            "leal 0x30(%%esi), %%ecx\n\t"
            "movl $0x3f800000, 0x6c(%%esi)\n\t"
            "pushl %%ecx\n\t"
            "fstps 0x68(%%esi)\n\t"
            "pushl %%ebx\n\t"
            "call " NFS_ASM_CODE(4476896) "\n\t"
            "addl $8, %%esp\n\t"
            : "+b"(object), "+S"(slots)
            :
            : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    } else {
        if (Global<const volatile unsigned>(NFS_AT(bss_00911234)) != 0)
            Global<volatile unsigned>(NFS_AT(bss_00911234)) = 0;
        // Read the incoming frame formal only on this branch; never write it.
        __asm__ volatile(
            "pushl %[incoming]\n\t"
            "pushl %%ebx\n\t"
            "call " NFS_ASM_CODE(4476896) "\n\t" // 444FE0
            "addl $8, %%esp"
            : "+b"(object)
            : [incoming] "m"(frame)
            : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    }

    // 470194..47023E: retain all seven outgoing words until the original
    // ADD ESP,1C. Helpers can mutate their own outgoing argument words.
    __asm__ volatile(
        "leal 0x70(%%esi), %%eax\n\t"
        "pushl %%ebx\n\t"
        "pushl %%eax\n\t"
        "call " NFS_ASM_CODE(4582704) "\n\t"
        "leal 0x30(%%ebx), %%ecx\n\t"
        "pushl %%ecx\n\t"
        "leal 0x70(%%esi), %%edx\n\t"
        "pushl %%edx\n\t"
        "leal 0x40(%%ebx), %%eax\n\t"
        "pushl %%eax\n\t"
        "movl $0, 0x7c(%%esi)\n\t"
        "movl $0, 0x8c(%%esi)\n\t"
        "movl $0, 0x9c(%%esi)\n\t"
        "call " NFS_ASM_CODE(7067968) "\n\t"
        "flds 0x44(%%ebx)\n\t"
        "flds 0x48(%%ebx)\n\t"
        "leal 0x90(%%esi), %%eax\n\t"
        "flds 0x40(%%ebx)\n\t"
        "pushl %%eax\n\t"
        "fchs\n\t"
        "leal 0x50(%%ebx), %%edx\n\t"
        "fstps 0x40(%%ebx)\n\t"
        "pushl %%edx\n\t"
        "fxch %%st(1)\n\t"
        "fchs\n\t"
        "fstps 0x44(%%ebx)\n\t"
        "fchs\n\t"
        "fstps 0x48(%%ebx)\n\t"
        "call " NFS_ASM_CODE(4584592) "\n\t"
        "flds 0xb0(%%ebx)\n\t"
        "movl 0x58(%%ebx), %%ecx\n\t"
        "flds 0x54(%%ebx)\n\t"
        "movl %%ecx, 0x2c(%%esi)\n\t"
        "fld %%st(1)\n\t"
        "addl $0x1c, %%esp\n\t"
        "fmuls 0x50(%%ebx)\n\t"
        "fstps 0x60(%%ebx)\n\t"
        "fmul %%st(1), %%st\n\t"
        "fstps 0x64(%%ebx)\n\t"
        "flds 0x2c(%%esi)\n\t"
        "fmul %%st(1), %%st\n\t"
        "fstps 0x68(%%ebx)\n\t"
        "fstp %%st(0)\n\t"
        "flds 0x44(%%ebx)\n\t"
        "flds 0x48(%%ebx)\n\t"
        "flds 0x40(%%ebx)\n\t"
        "fadds 0x60(%%ebx)\n\t"
        "fstps 0x60(%%ebx)\n\t"
        "fxch %%st(1)\n\t"
        "fadds 0x64(%%ebx)\n\t"
        "fstps 0x64(%%ebx)\n\t"
        "fadds 0x68(%%ebx)\n\t"
        "fstps 0x68(%%ebx)\n\t"
        : "+b"(object), "+S"(slots)
        :
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");

    if (At<unsigned char>(self, 0x2a0) != 0) {
        At<unsigned char>(self, 0x2a0) = 0;
        ::nfs::CopyWords(&At<unsigned char>(self, 0xe0), self, 0x38);
        __asm__ volatile("movl $0x3f800000, 0x2a4(%0)" :: "r"(self) : "memory");
    }

    // 47026B..470698: R = 1/step remains ST0 below every derivative.
    // Rounded groups store Z/W raw scratch, publish X/Y, then rescale the
    // published DWORDs. The CRT consumes only the turn value above R.
    __asm__ volatile(
        "flds 0x2a4(%%ebx)\n\t"
        "fcomps " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\t"
        "fnstsw %%ax\n\t"
        "testb $0x41, %%ah\n\t"
        "jne 1f\n\t"
        "flds " NFS_ASM_AT(sharedUnitAndBaseInterface, +0x0, 0x0089096c) "\n\t"
        "fdivs 0x2a4(%%ebx)\n\t"
        "flds 0x40(%%ebx)\n\t"
        "fsubs 0x120(%%ebx)\n\t"
        "flds 0x44(%%ebx)\n\t"
        "fsubs 0x124(%%ebx)\n\t"
        "flds 0x48(%%ebx)\n\t"
        "fsubs 0x128(%%ebx)\n\t"
        "fstps 0x18(%%esi)\n\t"
        "movl 0x18(%%esi), %%edx\n\t"
        "movl %%edx, 0x208(%%ebx)\n\t"
        "fxch %%st(1)\n\t"
        "fstps 0x200(%%ebx)\n\t"
        "fstps 0x204(%%ebx)\n\t"
        "fld %%st(0)\n\t"
        "fmuls 0x200(%%ebx)\n\t"
        "fstps 0x200(%%ebx)\n\t"
        "fld %%st(0)\n\t"
        "fmuls 0x204(%%ebx)\n\t"
        "fstps 0x204(%%ebx)\n\t"
        "fld %%st(0)\n\t"
        "fmuls 0x208(%%ebx)\n\t"
        "fstps 0x208(%%ebx)\n\t"
        "flds 0x50(%%ebx)\n\t"
        "fsubs 0x130(%%ebx)\n\t"
        "flds 0x54(%%ebx)\n\t"
        "fsubs 0x134(%%ebx)\n\t"
        "flds 0x58(%%ebx)\n\t"
        "fsubs 0x138(%%ebx)\n\t"
        "fstps 0x18(%%esi)\n\t"
        "movl 0x18(%%esi), %%eax\n\t"
        "movl %%eax, 0x218(%%ebx)\n\t"
        "fxch %%st(1)\n\t"
        "fstps 0x210(%%ebx)\n\t"
        "fstps 0x214(%%ebx)\n\t"
        "fld %%st(0)\n\t"
        "fmuls 0x210(%%ebx)\n\t"
        "fstps 0x210(%%ebx)\n\t"
        "fld %%st(0)\n\t"
        "fmuls 0x214(%%ebx)\n\t"
        "fstps 0x214(%%ebx)\n\t"
        "fld %%st(0)\n\t"
        "fmuls 0x218(%%ebx)\n\t"
        "fstps 0x218(%%ebx)\n\t"
        "flds 0x60(%%ebx)\n\t"
        "fsubs 0x140(%%ebx)\n\t"
        "flds 0x64(%%ebx)\n\t"
        "fsubs 0x144(%%ebx)\n\t"
        "flds 0x68(%%ebx)\n\t"
        "fsubs 0x148(%%ebx)\n\t"
        "fstps 0x18(%%esi)\n\t"
        "movl 0x18(%%esi), %%ecx\n\t"
        "movl %%ecx, 0x228(%%ebx)\n\t"
        "fxch %%st(1)\n\t"
        "fstps 0x220(%%ebx)\n\t"
        "fstps 0x224(%%ebx)\n\t"
        "fld %%st(0)\n\t"
        "fmuls 0x220(%%ebx)\n\t"
        "fstps 0x220(%%ebx)\n\t"
        "fld %%st(0)\n\t"
        "fmuls 0x224(%%ebx)\n\t"
        "fstps 0x224(%%ebx)\n\t"
        "fld %%st(0)\n\t"
        "fmuls 0x228(%%ebx)\n\t"
        "fstps 0x228(%%ebx)\n\t"
        "flds 0xb0(%%ebx)\n\t"
        "fsubs 0x190(%%ebx)\n\t"
        "fmul %%st(1), %%st\n\t"
        "fstps 0x270(%%ebx)\n\t"
        "flds 0xb4(%%ebx)\n\t"
        "fsubs 0x194(%%ebx)\n\t"
        "fmul %%st(1), %%st\n\t"
        "fstps 0x274(%%ebx)\n\t"
        "flds 0xb8(%%ebx)\n\t"
        "fsubs 0x198(%%ebx)\n\t"
        "fmul %%st(1), %%st\n\t"
        "fstps 0x278(%%ebx)\n\t"
        "flds 0xbc(%%ebx)\n\t"
        "fsubs 0x19c(%%ebx)\n\t"
        "fmul %%st(1), %%st\n\t"
        "fstps 0x27c(%%ebx)\n\t"
        "movw 0xc4(%%ebx), %%dx\n\t"
        "flds 0xc0(%%ebx)\n\t"
        "fsubs 0x1a0(%%ebx)\n\t"
        "subw 0x1a4(%%ebx), %%dx\n\t"
        "movzwl %%dx, %%eax\n\t"
        "fmul %%st(1), %%st\n\t"
        "movl %%eax, 0x2c(%%esi)\n\t"
        "fstps 0x280(%%ebx)\n\t"
        "fildl 0x2c(%%esi)\n\t"
        "fmul %%st(1), %%st\n\t"
        "call " NFS_ASM_TRUNCATE_X87 "\n\t"
        "flds 0xc8(%%ebx)\n\t"
        "fsubs 0x1a8(%%ebx)\n\t"
        "movw %%ax, 0x284(%%ebx)\n\t"
        "fmul %%st(1), %%st\n\t"
        "fstps 0x288(%%ebx)\n\t"
        "flds 0xcc(%%ebx)\n\t"
        "fsubs 0x1ac(%%ebx)\n\t"
        "fmul %%st(1), %%st\n\t"
        "fstps 0x28c(%%ebx)\n\t"
        "flds 0x70(%%ebx)\n\t"
        "fsubs 0x150(%%ebx)\n\t"
        "flds 0x74(%%ebx)\n\t"
        "fsubs 0x154(%%ebx)\n\t"
        "flds 0x78(%%ebx)\n\t"
        "fsubs 0x158(%%ebx)\n\t"
        "fstps 0x18(%%esi)\n\t"
        "movl 0x18(%%esi), %%ecx\n\t"
        "flds 0x7c(%%ebx)\n\t"
        "fsubs 0x15c(%%ebx)\n\t"
        "movl %%ecx, 0x238(%%ebx)\n\t"
        "fstps 0x1c(%%esi)\n\t"
        "movl 0x1c(%%esi), %%edx\n\t"
        "movl %%edx, 0x23c(%%ebx)\n\t"
        "fxch %%st(1)\n\t"
        "fstps 0x230(%%ebx)\n\t"
        "fstps 0x234(%%ebx)\n\t"
        "fld %%st(0)\n\t"
        "fmuls 0x230(%%ebx)\n\t"
        "fstps 0x230(%%ebx)\n\t"
        "fld %%st(0)\n\t"
        "fmuls 0x234(%%ebx)\n\t"
        "fstps 0x234(%%ebx)\n\t"
        "fld %%st(0)\n\t"
        "fmuls 0x238(%%ebx)\n\t"
        "fstps 0x238(%%ebx)\n\t"
        "fld %%st(0)\n\t"
        "fmuls 0x23c(%%ebx)\n\t"
        "fstps 0x23c(%%ebx)\n\t"
        "flds 0x90(%%ebx)\n\t"
        "fsubs 0x170(%%ebx)\n\t"
        "flds 0x94(%%ebx)\n\t"
        "fsubs 0x174(%%ebx)\n\t"
        "flds 0x98(%%ebx)\n\t"
        "fsubs 0x178(%%ebx)\n\t"
        "fstps 0x18(%%esi)\n\t"
        "movl 0x18(%%esi), %%eax\n\t"
        "flds 0x9c(%%ebx)\n\t"
        "fsubs 0x17c(%%ebx)\n\t"
        "movl %%eax, 0x258(%%ebx)\n\t"
        "fstps 0x1c(%%esi)\n\t"
        "movl 0x1c(%%esi), %%ecx\n\t"
        "fxch %%st(1)\n\t"
        "movl %%ecx, 0x25c(%%ebx)\n\t"
        "fstps 0x250(%%ebx)\n\t"
        "fstps 0x254(%%ebx)\n\t"
        "fld %%st(0)\n\t"
        "fmuls 0x250(%%ebx)\n\t"
        "fstps 0x250(%%ebx)\n\t"
        "fld %%st(0)\n\t"
        "fmuls 0x254(%%ebx)\n\t"
        "fstps 0x254(%%ebx)\n\t"
        "fld %%st(0)\n\t"
        "fmuls 0x258(%%ebx)\n\t"
        "fstps 0x258(%%ebx)\n\t"
        "fld %%st(0)\n\t"
        "fmuls 0x25c(%%ebx)\n\t"
        "fstps 0x25c(%%ebx)\n\t"
        "flds 0x80(%%ebx)\n\t"
        "fsubs 0x160(%%ebx)\n\t"
        "flds 0x84(%%ebx)\n\t"
        "fsubs 0x164(%%ebx)\n\t"
        "flds 0x88(%%ebx)\n\t"
        "fsubs 0x168(%%ebx)\n\t"
        "fstps 0x18(%%esi)\n\t"
        "movl 0x18(%%esi), %%edx\n\t"
        "flds 0x8c(%%ebx)\n\t"
        "fsubs 0x16c(%%ebx)\n\t"
        "movl %%edx, 0x248(%%ebx)\n\t"
        "fstps 0x1c(%%esi)\n\t"
        "movl 0x1c(%%esi), %%eax\n\t"
        "movl %%eax, 0x24c(%%ebx)\n\t"
        "fxch %%st(1)\n\t"
        "fstps 0x240(%%ebx)\n\t"
        "fstps 0x244(%%ebx)\n\t"
        "fld %%st(0)\n\t"
        "fmuls 0x240(%%ebx)\n\t"
        "fstps 0x240(%%ebx)\n\t"
        "fld %%st(0)\n\t"
        "fmuls 0x244(%%ebx)\n\t"
        "fstps 0x244(%%ebx)\n\t"
        "fld %%st(0)\n\t"
        "fmuls 0x248(%%ebx)\n\t"
        "fstps 0x248(%%ebx)\n\t"
        "fld %%st(0)\n\t"
        "fmuls 0x24c(%%ebx)\n\t"
        "fstps 0x24c(%%ebx)\n\t"
        "flds 0xa0(%%ebx)\n\t"
        "fsubs 0x180(%%ebx)\n\t"
        "flds 0xa4(%%ebx)\n\t"
        "fsubs 0x184(%%ebx)\n\t"
        "flds 0xa8(%%ebx)\n\t"
        "fsubs 0x188(%%ebx)\n\t"
        "fstps 0x18(%%esi)\n\t"
        "movl 0x18(%%esi), %%ecx\n\t"
        "flds 0xac(%%ebx)\n\t"
        "fsubs 0x18c(%%ebx)\n\t"
        "movl %%ecx, 0x268(%%ebx)\n\t"
        "fstps 0x1c(%%esi)\n\t"
        "movl 0x1c(%%esi), %%edx\n\t"
        "fxch %%st(1)\n\t"
        "movl %%edx, 0x26c(%%ebx)\n\t"
        "fstps 0x260(%%ebx)\n\t"
        "fstps 0x264(%%ebx)\n\t"
        "fld %%st(0)\n\t"
        "fmuls 0x260(%%ebx)\n\t"
        "fstps 0x260(%%ebx)\n\t"
        "fld %%st(0)\n\t"
        "fmuls 0x264(%%ebx)\n\t"
        "fstps 0x264(%%ebx)\n\t"
        "fld %%st(0)\n\t"
        "fmuls 0x268(%%ebx)\n\t"
        "fstps 0x268(%%ebx)\n\t"
        "fmuls 0x26c(%%ebx)\n\t"
        "fstps 0x26c(%%ebx)\n\t"
        "1:\n\t"
        : "+b"(object), "+S"(slots)
        :
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
}  // namespace nfs::math

NFS_BIND_CODE(0x004700d0, nfs::math::PublishFrameDeltas_4700d0);
NFS_DIAGNOSTIC_CODE(0x004700d0, nfs::math::PublishFrameDeltas_4700d0);
#else
#include "game/camera/views/frame_publication.h"
#include "game/math/f32_nan_selection.h"
#include "game/math/geometry/native_legacy_geometry.h"
#include "game/math/vectors/vector_transform.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/math/precision_arithmetic.h"
#include <bit>
#include <cstring>
namespace nfs::camera {
namespace {
template<class T> T Read(const void* p, unsigned offset) {
    T result; std::memcpy(&result, static_cast<const char*>(p) + offset, sizeof result); return result;
}
template<class T> void Write(void* p, unsigned offset, T value) {
    std::memcpy(static_cast<char*>(p) + offset, &value, sizeof value);
}
void Copy(void* to, const void* from, unsigned words) {
    for (unsigned i = 0; i < words; ++i) Write(to, i * 4, Read<unsigned>(from, i * 4));
}
}
void PublishCameraFrame(CameraFrame& output, const void* frame,
                        const volatile unsigned& stepWord,
                        FramePublicationEnvironment& environment) {
    if (environment.gate != 0) return;
    auto* self = reinterpret_cast<char*>(&output);
    const unsigned step = stepWord;
    Copy(self + 0xe0, self, 0x38);
    Write(self, 0x2a4, step);
    if (environment.overrideEnabled != 0 && environment.overrideSuppressed == 0) {
        if (environment.overridePublished == 0) environment.overridePublished = 1;
        float fixed[16];
        Copy(fixed, environment.overrideFrame, 16);
        math::WithPrecision([&]<class Real>() {
            for (unsigned i = 12; i < 15; ++i) fixed[i] = static_cast<float>(Real(fixed[i]) * 0.01f);
        });
        fixed[15] = 1;
        Copy(self, fixed, 16);
    } else {
        if (environment.overridePublished != 0) environment.overridePublished = 0;
        Copy(self, frame, 16);
    }
    float transpose[16];
    for (unsigned row = 0; row < 4; ++row)
        for (unsigned column = 0; column < 4; ++column)
            std::memcpy(transpose + row * 4 + column, self + (column * 4 + row) * 4, 4);
    transpose[3] = transpose[7] = transpose[11] = 0;
    math::eMulVector3(self + 0x40, transpose, self + 0x30);
    for (unsigned i = 0; i < 3; ++i)
        Write(self, 0x40 + i * 4, math::StoreCalculation32(-math::Calculation(Read<float>(self, 0x40 + i * 4))));
    math::NormaliseThreeBody(reinterpret_cast<float*>(self + 0x50), transpose + 8);
    math::WithPrecision([&]<class Real>() {
        const Real focus = Read<float>(self, 0xb0);
        const Real y = Read<float>(self, 0x54);
        const unsigned z = Read<unsigned>(self, 0x58);
        Write(self, 0x60, static_cast<float>(focus * Read<float>(self, 0x50)));
        Write(self, 0x64, static_cast<float>(focus * y));
        Write(self, 0x68, static_cast<float>(focus * std::bit_cast<float>(z)));
        for (unsigned i = 0; i < 3; ++i) {
            const unsigned eye = Read<unsigned>(self, 0x40 + i * 4);
            const unsigned offset = Read<unsigned>(self, 0x60 + i * 4);
            const float value = static_cast<float>(Real(std::bit_cast<float>(eye)) + std::bit_cast<float>(offset));
            // FLD eye; FADD offset chooses the larger quiet payload, with
            // the positive sign winning a tie after the preceding FCHS.
            Write(self, 0x60 + i * 4, math::SelectLoadedFloatNaN(eye, offset, std::bit_cast<unsigned>(value)));
        }
        if (output.resetHistory != 0) {
            output.resetHistory = 0;
            Copy(self + 0xe0, self, 0x38);
            output.step = 1;
        }
        if (!(output.step > 0)) return;
        // PC24 narrows the significand, not the x87 exponent. A positive
        // subnormal step can have a finite register reciprocal above FLT_MAX.
        const auto reciprocal = math::RoundCalculation<Real>(1.0 / math::Calculation(output.step));
        const auto group = [&](unsigned input, unsigned result, unsigned count, bool roundedDifference) {
            for (unsigned i = 0; i < count; ++i) {
                const auto difference = math::RoundCalculation<Real>(
                    math::Calculation(Read<float>(self, input + i * 4)) - Read<float>(self, input + 0xe0 + i * 4));
                if (roundedDifference) Write(self, result + i * 4, math::StoreCalculation32(difference));
                else Write(self, result + i * 4, math::StoreCalculation32(
                    math::RoundCalculation<Real>(difference * reciprocal)));
            }
            if (roundedDifference) for (unsigned i = 0; i < count; ++i)
                Write(self, result + i * 4, math::StoreCalculation32(
                    math::RoundCalculation<Real>(reciprocal * Read<float>(self, result + i * 4))));
        };
        group(0x40, 0x200, 3, true);
        group(0x50, 0x210, 3, true);
        group(0x60, 0x220, 3, true);
        group(0xb0, 0x270, 4, false);
        group(0xc0, 0x280, 1, false);
        const unsigned short difference = static_cast<unsigned short>(output.projectionAngle - Read<unsigned short>(self, 0x1a4));
        const auto angleRate = math::IntegerConversion::ToInt64(math::IntegerCalculationProduct<Real>(difference, reciprocal));
        Write(self, 0x284, static_cast<unsigned short>(angleRate));
        group(0xc8, 0x288, 2, false);
        group(0x70, 0x230, 4, true);
        group(0x90, 0x250, 4, true);
        group(0x80, 0x240, 4, true);
        group(0xa0, 0x260, 4, true);
    });
}
}
#endif
