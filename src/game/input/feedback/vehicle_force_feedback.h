#pragma once

#include "core/original.h"

#include <cstddef>
#include "game/sim/interface_registry.h"

namespace nfs::input {

// Per-channel vehicle feedback interface with an embedded registration list.
// Borrowed vehicle interfaces are resolved through the shared registry.
struct __attribute__((may_alias)) VehicleForceFeedback {
    unsigned vtable;
    void* registrationList;
    sim::InterfaceRegistry listStorage;
    int channel;
    unsigned char unk_1c;
    unsigned char unk_1d;
    unsigned char unk_1e[2];

    void Initialize(int channelIndex);
    void Destroy();
    void* Delete(const unsigned& flags);
    static void* NFS_THISCALL DeleteEntry(VehicleForceFeedback*, unsigned)
        __attribute__((naked, noipa));
    int DevicePresentUnchecked() const;
    bool HasDevice() const;
    int CanPlayHeading();
    void Reset();
    void Update(void* source);
};

static_assert(sizeof(VehicleForceFeedback) == 0x20);
static_assert(offsetof(VehicleForceFeedback, registrationList) == 4);
static_assert(offsetof(VehicleForceFeedback, listStorage) == 8);
static_assert(offsetof(VehicleForceFeedback, channel) == 0x18);
static_assert(offsetof(VehicleForceFeedback, unk_1c) == 0x1c);
static_assert(offsetof(VehicleForceFeedback, unk_1d) == 0x1d);

}  // namespace nfs::input
