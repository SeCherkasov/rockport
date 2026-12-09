#pragma once
#include "core/original.h"
#include <cstddef>

namespace nfs::audio {
// The library publishes one four-byte device solely to own its clock callback.
struct __attribute__((may_alias)) RegistryClockDevice {
    volatile unsigned table;

    static RegistryClockDevice* NFS_THISCALL Construct(RegistryClockDevice*);
    static unsigned NFS_THISCALL Destruct(RegistryClockDevice*);
    static RegistryClockDevice* NFS_THISCALL Delete(RegistryClockDevice*, unsigned flags);
    static unsigned Install();
    static int Tick();
private:
    static unsigned PublishActive(RegistryClockDevice*, unsigned reply);
    static unsigned FinishRetirement(RegistryClockDevice*, unsigned reply);
    static unsigned PublishInstalled(RegistryClockDevice*, unsigned reply);
    static unsigned long long QuantizeClock(int clock);
    static unsigned long long PublishClock(int rounded, unsigned quotient,
                                          unsigned shifted);
};
static_assert(sizeof(RegistryClockDevice) == 4);
static_assert(offsetof(RegistryClockDevice, table) == 0);
} // namespace nfs::audio
