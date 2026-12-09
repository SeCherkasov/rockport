#pragma once

#include "core/original.h"
#include "game/message/events/arena.h"
#include <cstddef>

namespace nfs::message {

struct __attribute__((may_alias)) RandomTriggerEvent {
    struct Choice { void* trigger; float weight; };
    QueuedEvent event;
    Choice choices[4];
    unsigned subjectKey;
    unsigned char unk_2c[4];

    static RandomTriggerEvent* NFS_THISCALL Initialize(
        RandomTriggerEvent*, void* first, unsigned firstWeightBits,
        void* second, unsigned secondWeightBits, void* third, unsigned thirdWeightBits,
        void* fourth, unsigned fourthWeightBits, unsigned subjectKey)
        __attribute__((naked, noipa));
    static void NFS_THISCALL Release(RandomTriggerEvent*) __attribute__((naked, noipa));
    static RandomTriggerEvent* NFS_THISCALL Delete(RandomTriggerEvent*, unsigned)
        __attribute__((naked, noipa));
    static void Make(const void*) __attribute__((naked, noipa));
    static unsigned Name();
    // Lua owns argument conversion; publication transports binary32 bits.
    static void PublishLua(RandomTriggerEvent*, void* first, unsigned firstWeightBits,
                           void* second, unsigned secondWeightBits,
                           void* third, unsigned thirdWeightBits,
                           void* fourth, unsigned fourthWeightBits, unsigned subjectKey);
};

static_assert(sizeof(RandomTriggerEvent::Choice) == 8);
static_assert(offsetof(RandomTriggerEvent, choices) == 8);
static_assert(offsetof(RandomTriggerEvent, choices[0].weight) == 0x0c);
static_assert(offsetof(RandomTriggerEvent, choices[3].weight) == 0x24);
static_assert(offsetof(RandomTriggerEvent, subjectKey) == 0x28);
static_assert(sizeof(RandomTriggerEvent) == 0x30);

} // namespace nfs::message
