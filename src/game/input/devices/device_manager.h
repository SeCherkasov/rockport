#pragma once

#include <cstddef>

#include "game/input/feedback/device_effect_entry.h"
#include "game/input/library/device_interfaces.h"

namespace nfs::input {

struct DeviceEvent;
struct DeviceEventQueue;
struct DeviceManager;
struct NativeDeviceState;

struct __attribute__((may_alias)) DeviceManagerDescription {
    unsigned unk_00;
    unsigned unk_04;
    int (*onDevice)(void* device, void* context, void* manager);
    void* context;
    unsigned eventCapacity;
    unsigned effectEntryCount;
};

struct __attribute__((may_alias)) DeviceManagerState {
    union { DeviceManagerInterface base; unsigned vtable; unsigned field_0; };
    union {
        DeviceManagerDescription description;
        struct {
            unsigned field_4;
            unsigned field_8;
            unsigned field_c;
            unsigned field_10;
            unsigned char pad_14[4];
            unsigned field_18;
        };
    };
    union { unsigned references; unsigned char pad_1c[4]; };
    union {
        struct { void* devices[32]; int deviceCount; };
        struct { void* field_20; unsigned char pad_24[0x80]; };
    };
    union { NativeDeviceState* mouse; unsigned unk_a4; unsigned field_a4; };
    union { NativeDeviceState* keyboard; unsigned unk_a8; unsigned field_a8; };
    union { NativeDeviceState* otherDevice; unsigned unk_ac; unsigned field_ac; };
    union { DeviceEventQueue* events; void* field_b0; };

    bool AddDevice(NativeDeviceState* device);
    bool RemoveDevice(NativeDeviceState* device);
    void Initialize(const DeviceManagerDescription* description);
    void Destroy();
    void* Delete(const unsigned& flags);
    int AddRef();
    int Release();
    void Poll();
    DeviceEvent* NextEvent();
    unsigned ReadUnkA4();
    static NativeDeviceState* NFS_THISCALL ReadKeyboard(DeviceManagerState* manager);
    unsigned ReadUnkAc();
};

struct __attribute__((may_alias)) DeviceManager {
    union {
        DeviceManagerState state;
        struct {
            unsigned field_0;
            unsigned char pad_4[0x14];
            unsigned field_18;
            unsigned char pad_1c[0x98];
        };
    };
    union { void* driver; void* field_b4; };
    union { DeviceEffectEntry* effectEntries; unsigned char* field_b8; };

    static DeviceManager* Current();
    static DeviceManager* Instance(const DeviceManagerDescription* description);
    void Initialize(const DeviceManagerDescription* description);
    void Destroy();
    void* Delete(const unsigned& flags);
    DeviceEffectEntry* FindFreeEffectEntry();
    int Enumerate();
    int OnEnumeratedDevice(void* descriptor);
};

static_assert(sizeof(DeviceManagerDescription) == 0x18);
static_assert(offsetof(DeviceManagerDescription, onDevice) == 8);
static_assert(sizeof(DeviceEffectEntry) == 0x7c);
static_assert(offsetof(DeviceEffectEntry, inUse) == 0x74);
static_assert(sizeof(DeviceManagerState) == 0xb4);
static_assert(offsetof(DeviceManagerState, base) == 0);
static_assert(offsetof(DeviceManagerState, description) == 4);
static_assert(offsetof(DeviceManagerState, references) == 0x1c);
static_assert(offsetof(DeviceManagerState, devices) == 0x20);
static_assert(offsetof(DeviceManagerState, deviceCount) == 0xa0);
static_assert(offsetof(DeviceManagerState, events) == 0xb0);
static_assert(sizeof(DeviceManager) == 0xbc);
static_assert(offsetof(DeviceManager, state) == 0);
static_assert(offsetof(DeviceManager, driver) == 0xb4);
static_assert(offsetof(DeviceManager, effectEntries) == 0xb8);

}  // namespace nfs::input
