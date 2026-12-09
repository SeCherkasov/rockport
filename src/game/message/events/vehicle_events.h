#pragma once

#include "core/original.h"
#include "game/message/events/arena.h"
#include <cstddef>

namespace nfs::message {

// Physical records occupy twelve bytes; the queued-event charge is sixteen.
struct __attribute__((may_alias)) EngineBlownEvent {
    QueuedEvent event;
    unsigned subject;

    static EngineBlownEvent* NFS_THISCALL Initialize(EngineBlownEvent*, unsigned);
    static EngineBlownEvent* Make(const void* source);
    static const char* Name();
    static void NFS_THISCALL Release(EngineBlownEvent*) __attribute__((naked, noipa));
    static EngineBlownEvent* NFS_THISCALL Delete(EngineBlownEvent*, unsigned)
        __attribute__((naked, noipa));
};

struct __attribute__((may_alias)) JointDetachedEvent {
    QueuedEvent event;
    unsigned subject;

    static JointDetachedEvent* NFS_THISCALL Initialize(JointDetachedEvent*, unsigned);
    static JointDetachedEvent* Make(const void* source);
    static unsigned Name();
    static void NFS_THISCALL Release(JointDetachedEvent*) __attribute__((naked, noipa));
    static JointDetachedEvent* NFS_THISCALL Delete(JointDetachedEvent*, unsigned)
        __attribute__((naked, noipa));
};

static_assert(offsetof(EngineBlownEvent, subject) == 8);
static_assert(offsetof(JointDetachedEvent, subject) == 8);
static_assert(sizeof(EngineBlownEvent) == 12);
static_assert(sizeof(JointDetachedEvent) == 12);

} // namespace nfs::message
