#pragma once

#include "core/original.h"
#include "game/message/events/arena.h"
#include <cstddef>

namespace nfs::message {

struct __attribute__((may_alias)) FireTriggerSpeedConditionEvent {
    QueuedEvent event;
    void* trigger;
    float speedThreshold;
    unsigned fireBelowThreshold;
    unsigned subjectKey;
    unsigned char unk_18[8];

    static FireTriggerSpeedConditionEvent* NFS_THISCALL Initialize(
        FireTriggerSpeedConditionEvent*, void*, unsigned thresholdBits,
        unsigned fireBelowThreshold, unsigned subjectKey) __attribute__((naked, noipa));
    static void NFS_THISCALL Release(FireTriggerSpeedConditionEvent*)
        __attribute__((naked, noipa));
    static FireTriggerSpeedConditionEvent* NFS_THISCALL Delete(
        FireTriggerSpeedConditionEvent*, unsigned) __attribute__((naked, noipa));
    static void Make(const void*) __attribute__((naked, noipa));
    static unsigned Name();
    // The Lua producer already owns argument conversion and arena allocation.
    static void PublishLua(FireTriggerSpeedConditionEvent*, void* trigger,
                           unsigned thresholdBits, unsigned below, unsigned key);
};

static_assert(offsetof(FireTriggerSpeedConditionEvent, trigger) == 8);
static_assert(offsetof(FireTriggerSpeedConditionEvent, speedThreshold) == 0x0c);
static_assert(offsetof(FireTriggerSpeedConditionEvent, fireBelowThreshold) == 0x10);
static_assert(offsetof(FireTriggerSpeedConditionEvent, subjectKey) == 0x14);
static_assert(sizeof(FireTriggerSpeedConditionEvent) == 0x20);

} // namespace nfs::message
