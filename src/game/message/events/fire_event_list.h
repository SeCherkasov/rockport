#pragma once

#include "core/original.h"
#include "game/message/events/arena.h"
#include <cstddef>

namespace nfs::message {

struct __attribute__((may_alias)) FireEventListEvent {
    QueuedEvent event;
    void* list;
    unsigned fireOnRetire;
    unsigned fireFlag;
    unsigned char unk_14[0x0c];

    static FireEventListEvent* NFS_THISCALL Initialize(
        FireEventListEvent*, void*, unsigned fireOnRetire, unsigned fireFlag)
        __attribute__((naked, noipa));
    static void NFS_THISCALL Release(FireEventListEvent*) __attribute__((naked, noipa));
    static FireEventListEvent* NFS_THISCALL Delete(FireEventListEvent*, unsigned)
        __attribute__((naked, noipa));
    static void Make(const void*) __attribute__((naked, noipa));
    static unsigned Name();
    // The existing scheduled producer embeds construction in its own scope.
    static void InitializeImmediate(FireEventListEvent*, void* list);
};

static_assert(offsetof(FireEventListEvent, list) == 8);
static_assert(offsetof(FireEventListEvent, fireOnRetire) == 0x0c);
static_assert(offsetof(FireEventListEvent, fireFlag) == 0x10);
static_assert(sizeof(FireEventListEvent) == 0x20);

} // namespace nfs::message
