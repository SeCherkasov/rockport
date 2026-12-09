#pragma once

#include <cstddef>
#include "core/hook.h"
#include "core/original.h"
#include "game/message/events/arena.h"

namespace nfs::race {
// ERestartRace, table8A7B30. Its 0x10 arena record only initializes the base.
struct __attribute__((may_alias)) RestartRaceEvent {
    message::QueuedEvent base;
    unsigned unk_08;
    unsigned unk_0c;

    static RestartRaceEvent* Construct(void* storage);
    void Destroy();
    static RestartRaceEvent* NFS_THISCALL ConstructEntry(void*)
        __attribute__((naked, noipa));
    static RestartRaceEvent* NFS_THISCALL DeleteEntry(RestartRaceEvent* self, unsigned flags)
        __attribute__((noipa, force_align_arg_pointer));
    // The native message argument is deliberately not inspected.
    static void FromMessage(void*) __attribute__((naked, noipa));

private:
    struct ConstructionFrame;
    struct DestructionFrame;
    struct MakeFrame;
    struct Construction;
    struct Destruction;
    struct Make;
    static RestartRaceEvent* ConstructIncoming(RestartRaceEvent*, ConstructionFrame*)
        __attribute__((noinline, noipa, force_align_arg_pointer));
    static void DestroyIncoming(RestartRaceEvent*, DestructionFrame*)
        __attribute__((noinline, noipa, force_align_arg_pointer));
    static void MakeIncoming(MakeFrame*)
        __attribute__((noinline, noipa, force_align_arg_pointer));
    static void RunConstruction(void*);
    static void ReleaseConstruction(void*);
    static void ReleaseConstructionBase(void*);
    static void ReleaseFade(void*);
    static void RunDestruction(void*);
    static void ReleaseDestruction(void*);
    static void RunMake(void*);
    static void ReleaseMake(void*);
    static void PrepareRaceRestart(void* heldWorld);
    static void PublishRestartMessage(ConstructionFrame&);
    static void RestoreWorldEffects();
    static void RestoreListenersAndCamera();
};
static_assert(offsetof(RestartRaceEvent, base) == 0);
static_assert(sizeof(RestartRaceEvent) == 0x10);
} // namespace nfs::race
