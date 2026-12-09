#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::message {

// Shared input-device owner constructed by 0x634370. Device virtual
// interfaces remain borrowed; ClearDevices deletes them through slot zero.
struct InputModule {
    static InputModule* Acquire();
    void SetEnabled(unsigned char value);
    void CollectDevices();
    void* DeviceAt(int index);
    void TickDevices();
    void ClearDevices();
    bool AnyActivity();
    unsigned char PublishSlotChanges();
    void StepQueues();
    void Update();

    unsigned char enabled;
    unsigned char pad_01[3];
    int count;
    void* devices[16];
    unsigned refused;
    unsigned lastClock;

private:
    // Preserve word-address calculation without imposing a new count limit.
    void*& DeviceSlot(int index);
    void AttachDevice(const char* factoryName);
};
static_assert(sizeof(InputModule) == 0x50);
static_assert(offsetof(InputModule, enabled) == 0);
static_assert(offsetof(InputModule, count) == 4);
static_assert(offsetof(InputModule, devices) == 8);
static_assert(offsetof(InputModule, refused) == 0x48);
static_assert(offsetof(InputModule, lastClock) == 0x4c);

void NFS_THISCALL StoreIOModuleByte(InputModule* self, unsigned char value);

}  // namespace nfs::message
