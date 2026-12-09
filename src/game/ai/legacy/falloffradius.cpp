#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/x87.h"
#include "game/ai/original_data/objects.h"

// FalloffRadius, zAI.obj.

namespace nfs::ai {
namespace {
inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

}  // namespace

// 0x00407900. The radius at which the given falloff drops to the given level:
// the scaled strength over the square of the distance, held down to no less
// than the level's own magnitude, and the root of the ratio taken.
__attribute__((naked)) long double FalloffRadius(
    float strength, float level, float distance) {
    asm volatile(
        "flds 4(%esp)\n\t"
        "fmuls " NFS_ASM_AT(rdata_00890D58, +0x0, 0x00890d58) "\n\t"
        "flds 12(%esp)\n\t"
        "fmuls 12(%esp)\n\t"
        "fdivr %st(1), %st\n\t"
        "flds 8(%esp)\n\t"
        "fabs\n\t"
        "fstps 12(%esp)\n\t"
        "fcoms 12(%esp)\n\t"
        "fnstsw %ax\n\t"
        "testb $65, %ah\n\t"
        "je 1f\n\t"
        "fstp %st(0)\n\t"
        "flds 12(%esp)\n\t"
        "1: fxch %st(1)\n\t"
        "fdiv %st(1), %st\n\t"
        "fsqrt\n\t"
        "fstp %st(1)\n\t"
        "ret");
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x00407900, nfs::ai::FalloffRadius);
NFS_DIAGNOSTIC_CODE(0x00407900, nfs::ai::FalloffRadius);
