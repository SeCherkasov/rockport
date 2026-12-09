#pragma once

#include "game/input/devices/device_state.h"

#include <cstddef>

namespace nfs::input {

// The allocation contains the accepted polling/effect state prefix. The
// remaining bytes have no established field contract here.
struct __attribute__((may_alias)) SteeringDevice {
    SteeringDeviceState state;
    unsigned char unk_4928[0x4fd0 - 0x4928];

    void Initialize(void* window);
    void Destroy();
    static void EnsureCreated();
    bool HasDevice(unsigned channel) const;
    void OpenChannels(void* window);
};

static_assert(offsetof(SteeringDevice, state) == 0);
static_assert(offsetof(SteeringDevice, unk_4928) == 0x4928);
static_assert(sizeof(SteeringDevice) == 0x4fd0);

}  // namespace nfs::input
