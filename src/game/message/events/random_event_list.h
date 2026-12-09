#pragma once

#include "core/original.h"
#include "game/message/events/arena.h"
#include <cstddef>

namespace nfs::message {

struct __attribute__((may_alias)) RandomEventListEvent {
    QueuedEvent event;
    void* list;
    unsigned char unk_0c[4];

    static RandomEventListEvent* NFS_THISCALL Initialize(RandomEventListEvent*, void* list)
        __attribute__((naked, noipa));
    static void NFS_THISCALL Release(RandomEventListEvent*) __attribute__((naked, noipa));
    static RandomEventListEvent* NFS_THISCALL Delete(RandomEventListEvent*, unsigned)
        __attribute__((naked, noipa));
    static RandomEventListEvent* Make(const void*) __attribute__((naked, noipa));
    static unsigned Name();
};

static_assert(offsetof(RandomEventListEvent, list) == 8);
static_assert(sizeof(RandomEventListEvent) == 0x10);

} // namespace nfs::message
