#pragma once

#include <cstddef>
#include "game/ai/controllers/pid_decisions.h"
#include "core/original.h"

#include "game/math/sampling/average_window.h"

namespace nfs::ai {

// Three owned averaging windows and the inline response window of the native
// controller. Virtual entries remain a separate physical compatibility boundary.
struct __attribute__((may_alias)) AdaptivePidController {
    unsigned vtable;
    PidTermBounds bounds[3];
    void* owner;
    unsigned unk_20;
    PidTermState termState[3];
    unsigned unk_3c[3];
    unsigned unk_48[3];
    unsigned unk_54;
    float gains[3];
    math::AverageWindow* channels[3];
    unsigned unk_70;
    math::AverageWindow response;

    AdaptivePidController* Initialize(void* owner, unsigned durationBits);
    void Destroy();
    static AdaptivePidController* NFS_THISCALL Delete(AdaptivePidController* self, unsigned flags);
    math::Calculation Output() const;
    float SaturatedRatio(float divisor) const;
    AdaptivePidView DecisionView();

    using AdaptScratch = PidAdaptScratch;
    static_assert(sizeof(AdaptScratch) == 8);
    static_assert(offsetof(AdaptScratch, roundedGain) == 4);

    // Raw packets borrow the physical argument cells, including native writes.
    math::Calculation ResponseTerm(volatile unsigned* actualArguments, volatile unsigned& weight);
    unsigned Adapt(volatile unsigned* actualArguments, AdaptScratch& scratch);
    unsigned AdaptSpan(const volatile unsigned* actualArguments);

private:
    struct Lifetime;
    static void ConstructMembers(void* payload);
    static void DestroyMembers(void* payload);
    static void ReleasePending(void* payload);
    static void UnwindMembers(void* payload);
};

static_assert(sizeof(PidTermBounds) == 8);
static_assert(sizeof(PidTermState) == 8);
static_assert(offsetof(AdaptivePidController, bounds) == 0x04);
static_assert(offsetof(AdaptivePidController, owner) == 0x1c);
static_assert(offsetof(AdaptivePidController, termState) == 0x24);
static_assert(offsetof(AdaptivePidController, unk_3c) == 0x3c);
static_assert(offsetof(AdaptivePidController, unk_48) == 0x48);
static_assert(offsetof(AdaptivePidController, gains) == 0x58);
static_assert(offsetof(AdaptivePidController, channels) == 0x64);
static_assert(offsetof(AdaptivePidController, response) == 0x74);
static_assert(sizeof(AdaptivePidController) == 0xac);

// Native packets contain binary32 words; Response overwrites S4 and Adapt S12.
math::Calculation NFS_THISCALL AdaptivePidResponseEntry(AdaptivePidController*, unsigned, unsigned, unsigned);
unsigned NFS_THISCALL AdaptivePidAdaptEntry(AdaptivePidController*, unsigned, unsigned, unsigned);
unsigned NFS_THISCALL AdaptivePidSpanEntry(AdaptivePidController*, unsigned, unsigned, unsigned, unsigned);

}  // namespace nfs::ai
