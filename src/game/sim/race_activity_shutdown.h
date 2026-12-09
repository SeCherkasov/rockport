#pragma once

#include "game/sim/activity.h"

namespace nfs::sim {

// Observed shutdown prefix only; this is not the complete native object size.
struct __attribute__((may_alias)) RaceActivityShutdown {
    SimActivity activity;
    RegisteredInterface listener48;
    RegisteredInterface listener50;
    RegisteredInterface coupledListener;
    RegisteredInterface nestedListener;

    void Destroy();
    // Native scalar deletion: by-value flags, full storage pointer result.
    static void* NFS_THISCALL Delete(void* storage, unsigned flags);

private:
    struct Destruction;
    void RestoreInterfaces();
    static void StopRacingPresence(volatile int* stage);
    static void RetireListener(RegisteredInterface& listener,
                               Destruction& destruction, int nextStage);
    void RetireCoupledListener(Destruction& destruction);
    static void RunDestruction(void* payload);
    static void ReleaseCredit(void* payload);
    static void ReleaseRemaining(void* payload);
};
static_assert(offsetof(RaceActivityShutdown, activity) == 0);
static_assert(offsetof(RaceActivityShutdown, listener48) == 0x48);
static_assert(offsetof(RaceActivityShutdown, listener50) == 0x50);
static_assert(offsetof(RaceActivityShutdown, coupledListener) == 0x58);
static_assert(offsetof(RaceActivityShutdown, nestedListener) == 0x60);

} // namespace nfs::sim
