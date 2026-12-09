#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/early_shared_numeric_operands.h"
#include "game/ai/pursuit/pursuit_jerk_tracking.h"
#include "game/ai/pursuit/aipursuit.h"
#include "game/math/legacy/rawmath.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::ai {
namespace {
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }

void FollowCoordinate(volatile float& previous, const volatile float& wanted,
                      const volatile float& fraction) {
    // Every axis reloads previous after subtraction; each FSTP is observable.
    asm volatile("flds %[wanted]\n\tfsubs %[previous]\n\tfmuls %[fraction]\n\t"
                 "fadds %[previous]\n\tfstps %[previous]"
       : [previous] "+m"(previous)
       : [wanted] "m"(wanted), [fraction] "m"(fraction) : "memory", "st");
}
unsigned Compare(long double value, const volatile float& threshold) {
    unsigned status;
    asm volatile("fldt %[value]\n\tfcomps %[threshold]\n\tfnstsw %%ax"
       : "=a"(status) : [value] "m"(value), [threshold] "m"(threshold)
       : "memory", "st");
    return status;
}
}

struct AIPursuit::JerkTrackingStep {
    AIPursuit* self;
    jerk::Target* heldTarget;
    volatile float* fraction;
    volatile float* squaredDistance;
    jerk::Body* body;
    unsigned pendingWord;
};

void AIPursuit::UpdateJerkArgument(volatile float& elapsed) {
    auto* const tracked = reinterpret_cast<jerk::Target*>(target);
    const unsigned char active = tracked->active;
    if (active == 0) return;
    // Native MOV CL replaces only the owner's low byte before PUSH ECX.
    JerkTrackingStep step{this, tracked, &elapsed, nullptr, nullptr,
        (reinterpret_cast<unsigned>(this) & 0xffffff00u) | active};
    AdvanceJerkDistance(step);
    const long double wanted = ReadJerkTargetLevel(step);
    const long double ratio = AdvanceJerkLevel(wanted, elapsed);
    ApplyJerkHysteresis(ratio);
}

void AIPursuit::PrepareJerkDistance(void* payload) {
    auto& step = *static_cast<JerkTrackingStep*>(payload);
    auto& fraction = *step.fraction;
    const auto& scale = Global<const volatile float>(NFS_AT(earlySharedFloat0p1));
    asm volatile("flds %[fraction]\n\tfmuls %[scale]\n\tfstps %[fraction]"
       : [fraction] "+m"(fraction) : [scale] "m"(scale) : "memory", "st");
    step.self->AdvanceJerkPosition(step);
}

void AIPursuit::AdvanceJerkPosition(JerkTrackingStep& step) {
    FollowCoordinate(jerkPositionX, step.heldTarget->position[0], *step.fraction);
    FollowCoordinate(jerkPositionY, step.heldTarget->position[1], *step.fraction);
    FollowCoordinate(jerkPositionZ, step.heldTarget->position[2], *step.fraction);
    // Re-read all three differences after their F32 publications. Preserve
    // native z*z + x*x, then + y*y and its single F32 packet publication.
    asm volatile("flds %[x]\n\tfsubs %[px]\n\tflds %[y]\n\tfsubs %[py]\n\t"
      "flds %[z]\n\tfsubs %[pz]\n\tfld %%st(0)\n\tfmul %%st(1),%%st\n\t"
      "fld %%st(3)\n\tfmul %%st(4),%%st\n\tfaddp %%st,%%st(1)\n\t"
      "fld %%st(2)\n\tfmul %%st(3),%%st\n\tfaddp %%st,%%st(1)\n\t"
      "fstps %[sum]\n\tfstp %%st(0)\n\tfstp %%st(0)\n\tfstp %%st(0)"
       : [sum] "=m"(*step.squaredDistance)
       : [x] "m"(step.heldTarget->position[0]), [y] "m"(step.heldTarget->position[1]),
         [z] "m"(step.heldTarget->position[2]), [px] "m"(jerkPositionX),
         [py] "m"(jerkPositionY), [pz] "m"(jerkPositionZ)
       : "memory", "st", "st(1)", "st(2)", "st(3)", "st(4)");
}

// The original outgoing square-root word is pending before fraction/position
// publications. Keep the actual word across the typed preparation stage and
// provider call, then capture the target before distance publication.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void AIPursuit::AdvanceJerkDistance(JerkTrackingStep& step) {
    static_assert(offsetof(JerkTrackingStep, fraction) == 8);
    static_assert(offsetof(JerkTrackingStep, squaredDistance) == 12);
    static_assert(offsetof(JerkTrackingStep, body) == 16);
    static_assert(offsetof(JerkTrackingStep, pendingWord) == 20);
    JerkTrackingStep* held = &step;
    const volatile unsigned frameAnchor = 0;
    asm volatile("lea %[anchor],%%eax\n\tpush 20(%%esi)\n\tmov %%esp,%%eax\n\tmov %%eax,12(%%esi)\n\t"
      "push %%esi\n\tcall %P[prepare]\n\tadd $4,%%esp\n\tcall %P[root]\n\t"
      "mov (%%esi),%%eax\n\tflds 0x278(%%eax)\n\tmov 0xbc(%%eax),%%edx\n\t"
      "fxch %%st(1)\n\tadd $4,%%esp\n\tfsub %%st(1),%%st\n\t"
      "mov 8(%%esi),%%ecx\n\tfmuls (%%ecx)\n\tfadd %%st(1),%%st\n\t"
      "fstps 0x278(%%eax)\n\tmov 0x1c(%%edx),%%ecx\n\tmov %%ecx,16(%%esi)\n\tfstp %%st(0)"
       : "+S"(held)
       : [anchor] "m"(frameAnchor), [prepare] "i"(&AIPursuit::PrepareJerkDistance),
         [root] "i"(&math::SquareRootRaw)
       : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
         "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

long double AIPursuit::ReadJerkTargetLevel(const JerkTrackingStep& step) {
    if (step.body == nullptr) {
        return Global<const volatile float>(NFS_AT(sharedFloatZero));
    }
    jerk::LevelSource* const source = step.body->table->reach(step.body);
    return source->table->read(source);
}

long double AIPursuit::AdvanceJerkLevel(long double wanted,
                                      const volatile float& fraction) {
    long double ratio;
    const auto& levelScale = Global<const volatile float>(NFS_AT(earlySharedFloatHalf));
    const auto& minimumDistance = Global<const volatile float>(NFS_AT(earlySharedFloat0p01));
    const auto& ratioScale = Global<const volatile float>(NFS_AT(earlySharedFloatTen));
    const auto& zero = Global<const volatile float>(NFS_AT(sharedFloatZero));
    // FST keeps the wide updated level alive for division; reloading the
    // published field here would introduce a new F32 rounding point.
    asm volatile("fldt %[wanted]\n\tflds %[previous]\n\tfxch %%st(1)\n\t"
      "fsub %%st(1),%%st\n\tfmuls %[fraction]\n\tfmuls %[levelScale]\n\t"
      "faddp %%st,%%st(1)\n\tfsts %[previous]\n\tflds %[distance]\n\t"
      "fcomps %[minimum]\n\tfnstsw %%ax\n\ttest $0x4100,%%ax\n\tjnz 1f\n\t"
      "fdivs %[distance]\n\tfmuls %[ratioScale]\n\tjmp 2f\n\t"
      "1:\n\tfstp %%st(0)\n\tflds %[zero]\n\t2:"
       : "=t"(ratio), [previous] "+m"(jerkLevel)
       : [wanted] "m"(wanted), [fraction] "m"(fraction), [levelScale] "m"(levelScale),
         [distance] "m"(jerkDistance), [minimum] "m"(minimumDistance),
         [ratioScale] "m"(ratioScale), [zero] "m"(zero)
       : "eax", "cc", "memory", "st(1)");
    return ratio;
}

void AIPursuit::ApplyJerkHysteresis(long double ratio) {
    if (circleThresholdOverride != 0) {
        const auto& lower = Global<const volatile float>(NFS_AT(rdata_008908A8));
        const unsigned flags = Compare(ratio, lower) & 0x4100u;
        // Native TEST AH,41 / JP: less/equal clear; unordered keeps state.
        if (flags == 0x100u || flags == 0x4000u) circleThresholdOverride = 0;
    } else {
        const auto& upper = Global<const volatile float>(NFS_AT(rdata_00890604));
        // Native TEST AH,1 / JNE: greater/equal set; unordered keeps state.
        if ((Compare(ratio, upper) & 0x100u) == 0) circleThresholdOverride = 1;
    }
}
}
