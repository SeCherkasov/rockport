#pragma once

#include "core/original.h"
#include <cstddef>

namespace nfs::math { struct ParameterGraph; }
namespace nfs::car {
union __attribute__((may_alias)) BurnoutPulseWord {
    volatile float value;
    volatile unsigned bits;
};

// Borrowed original stack words. The graph replaces strength, which later
// becomes the integer parity operand; neither use is a private copy.
struct __attribute__((may_alias)) BurnoutPulseArguments {
    volatile float elapsed;
    volatile float speed;
    BurnoutPulseWord strength;
    volatile unsigned flags;
    volatile float steering;
};

// Embedded at SuspensionRacer+0x10C. This pulse state owns no allocation.
struct __attribute__((may_alias)) SuspensionBurnoutPulse {
    volatile int cycles;
    volatile float phaseTimer;
    volatile float amplitude;
    volatile float idleTimer;

    void Update(BurnoutPulseArguments& incoming);
    static void NFS_THISCALL UpdateEntry(void*, float elapsed, float speed,
                                        float strength, unsigned flags,
                                        float steering);

private:
    bool SteeringCancels(BurnoutPulseArguments& incoming) const;
    void Advance(int heldCycles, BurnoutPulseArguments& incoming);
    void Reset();
    void Start(BurnoutPulseArguments& incoming);
};

struct BurnoutTuning {
    const math::ParameterGraph& response;
    const volatile float& strengthFloor;
    const volatile float& steeringLimit;
    const volatile float& idleLimit;
    const volatile float& idleSpeed;
    const volatile unsigned& reload;
    const volatile int& cycleCount;
};
void UpdateBurnoutPulse(SuspensionBurnoutPulse& pulse, BurnoutPulseArguments& incoming,
                        const BurnoutTuning& tuning);

static_assert(sizeof(BurnoutPulseWord) == 4);
static_assert(sizeof(BurnoutPulseArguments) == 20);
static_assert(offsetof(BurnoutPulseArguments, elapsed) == 0);
static_assert(offsetof(BurnoutPulseArguments, speed) == 4);
static_assert(offsetof(BurnoutPulseArguments, strength) == 8);
static_assert(offsetof(BurnoutPulseArguments, flags) == 12);
static_assert(offsetof(BurnoutPulseArguments, steering) == 16);
static_assert(offsetof(SuspensionBurnoutPulse, cycles) == 0);
static_assert(offsetof(SuspensionBurnoutPulse, phaseTimer) == 4);
static_assert(offsetof(SuspensionBurnoutPulse, amplitude) == 8);
static_assert(offsetof(SuspensionBurnoutPulse, idleTimer) == 12);
static_assert(sizeof(SuspensionBurnoutPulse) == 16);
}  // namespace nfs::car
