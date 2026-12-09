#pragma once

#include <cstddef>

namespace nfs::input {

struct DeviceRegistrationPrefix;

struct KindTwoDeviceRegistration {
    DeviceRegistrationPrefix* device;
    unsigned char unk_04[4];
};
static_assert(sizeof(KindTwoDeviceRegistration) == 8);
static_assert(offsetof(KindTwoDeviceRegistration, device) == 0);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern KindTwoDeviceRegistration kindTwoDeviceRegistration __asm__("kindTwoDeviceRegistration");
#endif

[[gnu::always_inline]] inline DeviceRegistrationPrefix* volatile& KindTwoInputDevice() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return kindTwoDeviceRegistration.device;
#else
    return *reinterpret_cast<DeviceRegistrationPrefix* volatile*>(0x0091f1e0u);
#endif
}

struct PadRegistrations {
    static constexpr unsigned Count = 8;
    static volatile PadRegistrations& Global();

    DeviceRegistrationPrefix* slots[Count];
};
static_assert(sizeof(PadRegistrations) == 0x20);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern PadRegistrations padRegistrations __asm__("padRegistrations");
#endif

inline volatile PadRegistrations& PadRegistrations::Global() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return padRegistrations;
#else
    return *reinterpret_cast<volatile PadRegistrations*>(0x0091F150u);
#endif
}

}  // namespace nfs::input
