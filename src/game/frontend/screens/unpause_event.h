#pragma once

#include <cstddef>
#include "core/original.h"
#include "game/message/events/arena.h"

namespace nfs::frontend {
// EUnPause, table8A76BC. Only the eight-byte queued-event prefix is initialized.
struct __attribute__((may_alias)) UnpauseEvent {
    message::QueuedEvent base;

    static UnpauseEvent* Construct(void* storage);
    static UnpauseEvent* NFS_THISCALL ConstructEntry(void*)
        __attribute__((noipa, force_align_arg_pointer));
    static UnpauseEvent* FromMessage() __attribute__((noipa, force_align_arg_pointer));
    void Destroy();
    static UnpauseEvent* NFS_THISCALL DeleteEntry(UnpauseEvent* self, unsigned flags)
        __attribute__((noipa, force_align_arg_pointer));

private:
    struct DestructionFrame;
    struct Destruction;
    static void DestroyIncoming(UnpauseEvent*, DestructionFrame*)
        __attribute__((noipa, force_align_arg_pointer));
    static void RunDestruction(void*);
    static void ReleaseBase(void*);
    static void ResumeRaceParameters();
};
static_assert(offsetof(UnpauseEvent, base) == 0);
static_assert(sizeof(UnpauseEvent) == 8);
} // namespace nfs::frontend
