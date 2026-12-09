#if defined(__i386__)
#include "game/camera/controllers/cubiccameramover.h"

#include "core/hook.h"
#include "game/camera/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::camera {
namespace {
// Borrowed anchor prefix and the native local packet, not allocation layouts.
struct __attribute__((may_alias)) CurveScaleAnchor {
    unsigned char unknown00[0x10];
    volatile unsigned sampleWord;
    volatile float range;
};
struct CurveScaleScratch {
    volatile float output[2];
    CubicCameraSampleTable curve;
};
static_assert(offsetof(CurveScaleAnchor, sampleWord) == 0x10);
static_assert(offsetof(CurveScaleAnchor, range) == 0x14);
static_assert(offsetof(CurveScaleScratch, curve) == 8);
static_assert(sizeof(CurveScaleScratch) == 28);

// Pass the raw sample word with its native EAX seed. ReadVector2 is the
// accepted TC2/RET8 boundary; its output aliases the start of this packet.
__attribute__((naked, noipa))
void SampleScaleCurve(CurveScaleScratch*, unsigned) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "andl $-16,%%esp\n\tsubl $8,%%esp\n\t"
        "movl 12(%%ebp),%%eax\n\tpushl %%eax\n\t"
        "movl 8(%%ebp),%%ecx\n\tpushl %%ecx\n\tleal 8(%%ecx),%%ecx\n\t"
        "call %P[sample]\n\t"
        "movl %%ebp,%%esp\n\tpopl %%ebp\n\t"
        ".cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret\n\t"
        : : [sample] "i"(&CubicCameraSampleTable::ReadVector2) : "memory");
}
}  // namespace

unsigned CubicCameraMover::ScaleByCurveBorrowed(CubicCameraMover* self,
    float* const volatile& actualVector, unsigned incomingReply) {
    auto* const anchor = static_cast<const volatile CurveScaleAnchor*>(
        static_cast<volatile CubicCameraMover*>(self)->receiverAnchor);
    CurveScaleScratch scratch;
    unsigned sample;
    unsigned reply = incomingReply;
    const auto* cutoff = reinterpret_cast<const volatile float*>(NFS_AT(sharedFloatZero));
    const auto* numerator = reinterpret_cast<const volatile float*>(NFS_AT(rdata_00894727, 5));

    // FCOM keeps the wide loaded range alive through the guard and FDIVR.
    // JNP drops ordered <=; unordered follows the sampling path. FNSTSW
    // replaces AX only on the early reply. Both paths balance the x87 stack.
    asm volatile(
        "flds %[range]\n\tfcoms %[cutoff]\n\tfnstsw %%ax\n\t"
        "testb $0x41,%%ah\n\tjnp 1f\n\t"
        "fsts 16(%[packet])\n\tfdivrs %[numerator]\n\t"
        "movl $5,8(%[packet])\n\tmovl $0,12(%[packet])\n\t"
        "movl %[data],24(%[packet])\n\tfstps 20(%[packet])\n\t"
        "movl %[at],%%eax\n\tmovl $1,%[sample]\n\tjmp 2f\n\t"
        "1: fstp %%st(0)\n\tmovl $0,%[sample]\n\t2:\n\t"
        : "+&a"(reply), [sample] "=&r"(sample)
        : [range] "m"(anchor->range), [at] "m"(anchor->sampleWord),
          [packet] "r"(&scratch), [cutoff] "m"(*cutoff),
          [numerator] "m"(*numerator), [data] "i"(NFS_AT(data_008EE02C, 0xa0))
        : "cc", "memory", "st");
    if (!sample) return reply;

    SampleScaleCurve(&scratch, reply);
    // The first output FLD precedes the true original S4 read. Keep the
    // two multiplies and their individual F32 stores in native order.
    asm volatile(
        "flds %[x]\n\tmovl (%[actual]),%%eax\n\t"
        "fmuls (%%eax)\n\tfstps (%%eax)\n\t"
        "flds %[z]\n\tfmuls 8(%%eax)\n\tfstps 8(%%eax)\n\t"
        : "=&a"(reply)
        : [x] "m"(scratch.output[0]), [z] "m"(scratch.output[1]),
          [actual] "r"(&actualVector)
        : "memory", "st");
    return reply;
}

unsigned CubicCameraMover::ScaleByCurve(float* vector, unsigned incomingReply) {
    float* volatile home = vector;
    return ScaleByCurveBorrowed(this, home, incomingReply);
}

unsigned NFS_THISCALL CubicCameraMover::ScaleByCurveEntry(CubicCameraMover*, float*) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "andl $-16,%%esp\n\tsubl $4,%%esp\n\t"
        "pushl %%eax\n\tleal 8(%%ebp),%%eax\n\tpushl %%eax\n\tpushl %%ecx\n\t"
        "call %P[operation]\n\t"
        "movl %%ebp,%%esp\n\tpopl %%ebp\n\t"
        ".cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret $4\n\t"
        : : [operation] "i"(&CubicCameraMover::ScaleByCurveBorrowed) : "memory");
}
}  // namespace nfs::camera

NFS_BIND_CODE(0x0047CE80, nfs::camera::CubicCameraMover::ScaleByCurveEntry);
NFS_DIAGNOSTIC_CODE(0x0047CE80, nfs::camera::CubicCameraMover::ScaleByCurveEntry);

#endif
