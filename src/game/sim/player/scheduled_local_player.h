#pragma once

#include "game/sim/player/local_player.h"

namespace nfs::sim {

// The A0 factory extends the established LocalPlayer prefix with a separate
// WorldUpdate subscription. The last allocation word is not initialized.
struct __attribute__((may_alias)) ScheduledLocalPlayer {
    LocalPlayer player;
    RegisteredInterface worldInterface;
    union { unsigned volatile unknown94; void* volatile phaseTarget; };
    unsigned volatile worldTask;
    unsigned unknown9c;

    static ScheduledLocalPlayer* Initialize(void* storage,
                                            volatile unsigned* arguments);
    static void* Create(const volatile unsigned* arguments);

    // World interface +8C publishes the target consumed by AdvanceHeldPhase.
    static unsigned NFS_THISCALL AttachPhaseTarget(
        RegisteredInterface* worldFace, void* target) __attribute__((naked, noipa));

    void Destroy();
    // Native scalar deletion: by-value flags, full storage pointer result.
    static void* NFS_THISCALL Delete(void* storage, unsigned flags);
    static void NFS_THISCALL ReleaseStorage(void* storage);
    static void DestroyBorrowed(ScheduledLocalPlayer* player,
                                volatile unsigned* savedSelf,
                                volatile int* stage);
    static unsigned long long AdvanceHeldPhase(
        ScheduledLocalPlayer* player, unsigned incomingEcx);

private:
    static unsigned long long PreparePhaseAttachment(
        ScheduledLocalPlayer* player, unsigned target)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned long long ResolvePhaseAttachment(
        ScheduledLocalPlayer* player, unsigned identity)
        __attribute__((noipa, force_align_arg_pointer));

    struct Construction;
    struct Allocation;
    static void Construct(void* payload);
    static void ReleaseCredit(void* payload);
    static void ReleaseRemaining(void* payload);
    static void Allocate(void* payload);
    static void ReleaseAllocation(void* payload);

    // Physical packets retain their unwritten fourth word and incoming key.
    static void InitializeBase(ScheduledLocalPlayer* player,
                               volatile unsigned* arguments);
    static void InitializeWorldInterface(ScheduledLocalPlayer* player);
    static ScheduledLocalPlayer* ConstructReserved(
        void* storage, const volatile unsigned* arguments);
    static unsigned RegisterWorldTask(ScheduledLocalPlayer* player,
                                       volatile unsigned* arguments,
                                       volatile int* stage);
};

static_assert(sizeof(ScheduledLocalPlayer) == 0xa0);
static_assert(offsetof(ScheduledLocalPlayer, player) == 0);
static_assert(offsetof(ScheduledLocalPlayer, worldInterface) == 0x8c);
static_assert(offsetof(ScheduledLocalPlayer, unknown94) == 0x94);
static_assert(offsetof(ScheduledLocalPlayer, phaseTarget) == 0x94);
static_assert(offsetof(ScheduledLocalPlayer, worldTask) == 0x98);
static_assert(offsetof(ScheduledLocalPlayer, unknown9c) == 0x9c);

} // namespace nfs::sim
