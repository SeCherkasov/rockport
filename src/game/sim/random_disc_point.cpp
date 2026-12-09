#if defined(__x86_64__)
#include "game/math/native_transcendentals.h"
#include "game/math/scalar/turn_units.h"
#include "game/sim/random.h"

namespace nfs::sim {
// 0x00406340 consumes two consecutive draws and publishes X, zero, Z.
float* SimulationRandom::DrawDiscPoint(float* output) {
    auto& stream = Shared();
    return math::WithPrecision([&]<class Real> {
        const Real turn = static_cast<Real>(stream.Next()) * math::turnUnits.radiansPerTurn;
        const float angle = static_cast<float>(turn * Real{0x1p-16});
        const Real radius = static_cast<Real>(SquareRoot(stream.Unit()));
        output[0] = static_cast<float>(Sine(angle) * radius);
        output[1] = 0.0f;
        output[2] = static_cast<float>(Cosine(angle) * radius);
        return output;
    });
}
} // namespace nfs::sim
#else
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/math/scalar/turn_units.h"
#include "game/sim/random.h"
#include "game/math/legacy/rawmath.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::sim {
namespace {
__attribute__((always_inline)) inline const volatile float& FloatAt(unsigned address) {
    return *reinterpret_cast<const volatile float*>(address);
}

// First draw is interpreted as signed DWORD, then rounded once into the
// original turn cell. The second Shared/Next pair runs after this publication.
__attribute__((naked, noipa)) void StoreDiscTurn(volatile unsigned*) {
    asm volatile(
        "mov 4(%%esp),%%edx\n\tfildl 4(%%edx)\n\t"
        "fmuls %[turn_scale]\n\tfmuls %[unit_scale]\n\tfstps 8(%%edx)\n\tret\n\t"
        : : [turn_scale] "m"(::nfs::math::turnUnits.radiansPerTurn),
            [unit_scale] "m"(FloatAt(NFS_AT(sharedFixed16Unit))));
}

// The accepted root consumes one raw F32 word and returns live ST0. Keep that
// radius live through FSIN/FCOS, with original scratch/output aliasing and no
// C++ long-double store/reload between the root and the final radius pop.
__attribute__((naked, noipa)) float* PublishDiscPoint(volatile unsigned*, float* const volatile*) {
    asm volatile(
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tand $-16,%%esp\n\tsub $12,%%esp\n\t"
        "mov 8(%%ebp),%%edx\n\tfildl 4(%%edx)\n\tfmuls %[unit_scale]\n\t"
        "fstps (%%edx)\n\tpush (%%edx)\n\tcall %P[root]\n\t"
        "mov 8(%%ebp),%%ecx\n\tflds 8(%%ecx)\n\tmov 12(%%ebp),%%edx\n\tmov (%%edx),%%eax\n\t"
        "fmuls %[angle_scale]\n\tmovl $0,16(%%ecx)\n\tfld %%st(0)\n\tfsin\n\t"
        "fmul %%st(2),%%st\n\tfstps 12(%%ecx)\n\tmov 12(%%ecx),%%edx\n\tmov %%edx,(%%eax)\n\t"
        "fcos\n\tmov 16(%%ecx),%%edx\n\tmov %%edx,4(%%eax)\n\t"
        "fmul %%st(1),%%st\n\tfstps 20(%%ecx)\n\tmov 20(%%ecx),%%edx\n\tmov %%edx,8(%%eax)\n\t"
        "fstp %%st(0)\n\tmov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret\n\t"
        : : [unit_scale] "m"(FloatAt(NFS_AT(sharedFixed16Unit))),
            [angle_scale] "m"(FloatAt(NFS_AT(sharedUnitAndBaseInterface))),
            [root] "i"(&math::SquareRootRaw));
}
}

float* SimulationRandom::DrawDiscPointIncoming(volatile unsigned* frame,
                                              float* const volatile* actualOutput) {
    // Frame[0] is E-18's pending root word; frame[1..5] are the five native
    // locals E-14..E-4: draw, turn, rounded X, zero, rounded Z.
    auto& first = Shared();
    frame[1] = first.Next();
    StoreDiscTurn(frame);
    auto& second = Shared();
    frame[1] = second.Next();
    return PublishDiscPoint(frame, actualOutput);
}

float* SimulationRandom::DrawDiscPoint(float* output) {
    return DrawDiscPointEntry(output);
}
float* SimulationRandom::DrawDiscPointEntry(float*) {
    asm volatile(
        "sub $24,%%esp\n\t.cfi_adjust_cfa_offset 24\n\t"
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-32\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tand $-16,%%esp\n\tsub $8,%%esp\n\t"
        "lea 32(%%ebp),%%eax\n\tpush %%eax\n\tlea 4(%%ebp),%%eax\n\tpush %%eax\n\tcall %P[draw]\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,28\n\t"
        "add $24,%%esp\n\t.cfi_adjust_cfa_offset -24\n\tret\n\t"
        : : [draw] "i"(&SimulationRandom::DrawDiscPointIncoming));
}
}

NFS_BIND_CODE(0x00406340, nfs::sim::SimulationRandom::DrawDiscPointEntry);
NFS_DIAGNOSTIC_CODE(0x00406340, nfs::sim::SimulationRandom::DrawDiscPointEntry);

#endif
