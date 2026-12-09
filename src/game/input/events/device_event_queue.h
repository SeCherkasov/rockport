#pragma once

#include "game/input/events/device_event.h"

namespace nfs::input {

// Owns the counted record array. A full queue still overwrites its write
// record, and destruction leaves all three record pointers untouched.
struct __attribute__((may_alias)) DeviceEventQueue {
    unsigned vtable;
    unsigned count;
    DeviceEventRecord* records;
    DeviceEventRecord* write;
    DeviceEventRecord* read;

    void Initialize(unsigned count);
    void Destroy();
    void* Delete(const unsigned& flags);
    DeviceEventRecord* DiscardPending();
    DeviceEvent* Next();
    int Post(const DeviceEvent* event);
};

static_assert(sizeof(DeviceEventQueue) == 0x14);
static_assert(offsetof(DeviceEventQueue, vtable) == 0x0);
static_assert(offsetof(DeviceEventQueue, count) == 0x4);
static_assert(offsetof(DeviceEventQueue, records) == 0x8);
static_assert(offsetof(DeviceEventQueue, write) == 0xc);
static_assert(offsetof(DeviceEventQueue, read) == 0x10);

}  // namespace nfs::input
