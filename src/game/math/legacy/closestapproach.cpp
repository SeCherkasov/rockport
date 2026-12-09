#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "core/original_data/shared/collision_numeric_operands.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/math/legacy/rawmath.h"
#include "core/preserve.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
}  // namespace nfs::math



// 0x0076F010: ECX/ESI are positions, EAX/EDX are steps, and the one
// caller-cleaned stack word points to the closing-speed output. The existing
// register adapter remains; the arithmetic body returns one wide ST(0).
//
// Each difference triple is loaded at depth three and rounded Z, X, Y.
// NormaliseIntoGated receives the rounded apart triple and writes a separate
// aligned triple. Closing speed is negated before its only float store.
// The subsequent squared drift, projection and quotient remain wide.
//
// The nonpop FCOM/FNSTSW gate tests AH & 5. Less produces mask 1 (odd
// parity), so it falls through to 3.0; greater/equal produce 0 and unordered
// produces 5 (even parity), so JP takes the division path. The final divide
// computes -1 / squared drift before multiplying the wide projection.
// This restores the ordered numeric graph; the adapter/private compiler
// frame and wider incoming publication contracts require separate evidence.

namespace nfs::math {
namespace {

// 0x0040FE20 -- NormaliseIntoGated, ours since math/tableangle.cpp. It answers
// the destination in eax; the original ignores that, and so do we.
using NormaliseFn = float*(const float* src, float* dst);

long double TimeToClosestApproachBody(const float* here, const float* there,
                                      const float* hereStep,
                                      const float* thereStep, float* closing) {
    // After the original POP EDI, the nine words are drift XYZ, apart XYZ,
    // and aligned XYZ. Raw moves preserve each intermediate float payload.
    alignas(4) float words[9];
    float* frame = words;
    __asm__ volatile(
        "flds (%%ecx)\n\t"
        "fsubs (%%esi)\n\t"
        "movl 4(%%ecx), %%ebx\n\t"
        "movl 8(%%ecx), %%ecx\n\t"
        "movl %%ecx, 32(%%edi)\n\t"
        "movl %%ebx, 28(%%edi)\n\t"
        "flds 28(%%edi)\n\t"
        "fsubs 4(%%esi)\n\t"
        "flds 32(%%edi)\n\t"
        "fsubs 8(%%esi)\n\t"
        "fstps 32(%%edi)\n\t"
        "movl 32(%%edi), %%ecx\n\t"
        "movl %%ecx, 8(%%edi)\n\t"
        "fxch %%st(1)\n\t"
        "fstps (%%edi)\n\t"
        "movl (%%edi), %%ecx\n\t"
        "movl %%ecx, 12(%%edi)\n\t"
        "fstps 4(%%edi)\n\t"
        "movl 4(%%edi), %%ecx\n\t"
        "flds (%%eax)\n\t"
        "movl %%ecx, 16(%%edi)\n\t"
        "fsubs (%%edx)\n\t"
        "movl 8(%%edi), %%ecx\n\t"
        "movl %%ecx, 20(%%edi)\n\t"
        "movl 4(%%eax), %%ecx\n\t"
        "movl 8(%%eax), %%eax\n\t"
        "movl %%ecx, 28(%%edi)\n\t"
        "flds 28(%%edi)\n\t"
        "fsubs 4(%%edx)\n\t"
        "movl %%eax, 32(%%edi)\n\t"
        "flds 32(%%edi)\n\t"
        "fsubs 8(%%edx)\n\t"
        "fstps 8(%%edi)\n\t"
        "movl 8(%%edi), %%ecx\n\t"
        "fxch %%st(1)\n\t"
        "movl %%ecx, 32(%%edi)\n\t"
        "fstps 24(%%edi)\n\t"
        "movl 24(%%edi), %%edx\n\t"
        "movl %%edx, (%%edi)\n\t"
        "fstps 28(%%edi)\n\t"
        "movl 28(%%edi), %%eax\n\t"
        "movl %%eax, 4(%%edi)\n\t"
        "movl %%ecx, 8(%%edi)\n\t"
        : "+a"(hereStep), "+c"(here), "+d"(thereStep)
        : "S"(there), "D"(frame)
        : "ebx", "memory", "st", "st(1)", "st(2)");

    // All six differences have rounded, and the x87 stack is empty here.
    ::nfs::Named<NormaliseFn>(&::nfs::math::NormaliseIntoGated)(words + 3,
                                                           words + 6);

    long double answer;
    __asm__ volatile(
        "flds 8(%%edi)\n\t"
        "fmuls 32(%%edi)\n\t"
        "flds 4(%%edi)\n\t"
        "fmuls 28(%%edi)\n\t"
        "faddp %%st, %%st(1)\n\t"
        "flds (%%edi)\n\t"
        "fmuls 24(%%edi)\n\t"
        "faddp %%st, %%st(1)\n\t"
        "fchs\n\t"
        "fstps (%%ecx)\n\t"
        "flds 8(%%edi)\n\t"
        "fmuls 8(%%edi)\n\t"
        "flds 4(%%edi)\n\t"
        "fmuls 4(%%edi)\n\t"
        "faddp %%st, %%st(1)\n\t"
        "flds (%%edi)\n\t"
        "fmuls (%%edi)\n\t"
        "faddp %%st, %%st(1)\n\t"
        "fcoms " NFS_ASM_AT(sharedGeometryEpsilon, +0x0, 0x00891218) "\n\t"  // 0x00891218
        "fnstsw %%ax\n\t"
        "testb $5, %%ah\n\t"
        "jp .Lclosest_divide_%=\n\t"
        "fstp %%st(0)\n\t"
        "flds " NFS_ASM_AT(sharedFloatThree, +0x0, 0x008b5a90) "\n\t"  // 0x008B5A90
        "jmp .Lclosest_done_%=\n\t"
        ".Lclosest_divide_%=:\n\t"
        "flds 20(%%edi)\n\t"
        "fmuls 8(%%edi)\n\t"
        "flds 16(%%edi)\n\t"
        "fmuls 4(%%edi)\n\t"
        "faddp %%st, %%st(1)\n\t"
        "flds (%%edi)\n\t"
        "fmuls 12(%%edi)\n\t"
        "faddp %%st, %%st(1)\n\t"
        "flds " NFS_ASM_AT(earlySharedFloatNegativeOne, +0x0, 0x00890da8) "\n\t"  // 0x00890DA8
        "fdiv %%st(2), %%st\n\t"
        "fmulp %%st, %%st(1)\n\t"
        "fstp %%st(1)\n\t"
        ".Lclosest_done_%=:\n\t"
        : "=t"(answer)
        : "D"(frame), "c"(closing)
        : "eax", "cc", "memory", "st(1)", "st(2)");
    return answer;
}

}  // namespace

NFS_TAKE_ECX_ESI_EAX_EDX_CDECL_R(1, long double, TimeToClosestApproach,
                                 (const float*, const float*, const float*,
                                  const float*, float*),
                                 TimeToClosestApproachBody)

}  // namespace nfs::math

NFS_BIND_CODE(0x0076f010, nfs::math::TimeToClosestApproach);
NFS_DIAGNOSTIC_CODE(0x0076f010, nfs::math::TimeToClosestApproach);
