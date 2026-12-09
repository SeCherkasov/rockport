#pragma once

#include <cstddef>

#include "core/original.h"
#include "game/input/library/device_interfaces.h"

namespace nfs::input {

struct __attribute__((may_alias)) DeviceEffectRequest {
    unsigned kind;
    unsigned gain;
    unsigned magnitude;
    unsigned duration;
    unsigned unk_10;
    unsigned samplePeriod;
    unsigned triggerButton;
    unsigned triggerRepeat;
    unsigned coordinateMode;
    unsigned axisCount;
    unsigned axes[3];
    unsigned directions[3];
    unsigned attackLevel;
    unsigned attackTime;
    unsigned fadeLevel;
    unsigned fadeTime;
    unsigned typeWords[6];

    void Initialize();
    void CopyFrom(const DeviceEffectRequest* source);
};

struct __attribute__((may_alias)) DeviceEffectState {
    union { DeviceEffectInterface base; unsigned vtable; };
    DeviceEffectRequest request;
    void* device;
    unsigned running;
    unsigned char inUse;
    unsigned char unk_75[3];

    void Initialize();
    void Configure(void* const& deviceArgument, const void* const& requestArgument);
    void Destroy();
    void* Delete(const unsigned& flags);
    void MarkUnused();
    unsigned ReadRunning() const;
    void* ReadDevice() const;
    void CopyRequest(void* target) const;
};

// Composition preserves the two native tables without a C++ virtual hierarchy.
struct __attribute__((may_alias)) DeviceEffectEntry {
    union {
        DeviceEffectState state;
        struct {
            unsigned char unk_00[0x74];
            unsigned char inUse;
            unsigned char unk_75[3];
        };
    };
    void* effect;

    void Initialize();
    void Configure(void* const& deviceArgument, const void* const& requestArgument);
    // GetStatus writes to the physical entry's actual request argument cell.
    void RecreateFromArgument(const void*& requestArgument);
    static void NFS_THISCALL RecreateEntry(DeviceEffectEntry*, const void*)
        __attribute__((naked, noipa));
    void Destroy();
    void* Delete(const unsigned& flags);
    void* DeleteArrayOrObject(const unsigned& flags);
    int RefreshRunning();
    int Start();
    int Stop();

private:
    int DestroyRaw();
    friend int NFS_THISCALL Release_7f2f16(void* self);
};

static_assert(sizeof(DeviceEffectRequest) == 0x68);
static_assert(offsetof(DeviceEffectRequest, typeWords) == 0x50);
static_assert(sizeof(DeviceEffectState) == 0x78);
static_assert(offsetof(DeviceEffectState, base) == 0);
static_assert(offsetof(DeviceEffectState, request) == 4);
static_assert(offsetof(DeviceEffectState, device) == 0x6c);
static_assert(offsetof(DeviceEffectState, running) == 0x70);
static_assert(offsetof(DeviceEffectState, inUse) == 0x74);
static_assert(sizeof(DeviceEffectEntry) == 0x7c);
static_assert(offsetof(DeviceEffectEntry, inUse) == 0x74);
static_assert(offsetof(DeviceEffectEntry, effect) == 0x78);

void* NFS_THISCALL Construct_7f2bd1(void* self);
int NFS_THISCALL Release_7f2f16(void* self);

}  // namespace nfs::input
