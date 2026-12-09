#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::init {
// EReloadGame, table 8A72DC. Only the observed queued-event prefix is named;
// queueCharge is accounting data, not a declaration of allocation size.
struct __attribute__((may_alias)) ReloadGameEvent {
    volatile unsigned field_0;
    volatile unsigned queueCharge;

    void Destroy();
    ReloadGameEvent* Delete(const volatile unsigned& flags);
    static void NFS_THISCALL DestroyEntry(ReloadGameEvent*) __attribute__((naked, noipa));
    static ReloadGameEvent* NFS_THISCALL DeleteEntry(ReloadGameEvent*, unsigned)
        __attribute__((naked, noipa));

private:
    struct DestructionFrame;
    struct Destruction;
    static void DestroyIncoming(ReloadGameEvent*, DestructionFrame*)
        __attribute__((noipa, force_align_arg_pointer));
    static ReloadGameEvent* DeleteIncoming(ReloadGameEvent*, const volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
    static void RunDestruction(void*);
    static void ReleaseBase(void*);
};
static_assert(offsetof(ReloadGameEvent, field_0) == 0);
static_assert(offsetof(ReloadGameEvent, queueCharge) == 4);
}  // namespace nfs::init
