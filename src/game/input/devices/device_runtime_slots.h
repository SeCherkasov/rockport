#pragma once

#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#endif

namespace nfs::input {

struct DeviceManager;
struct DeviceRegistrationPrefix;
struct SteeringDevice;

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern DeviceManager* actionDispatcherSlot __asm__("actionDispatcherSlot");
extern SteeringDevice* steeringDeviceSlot __asm__("steeringDeviceSlot");
extern DeviceRegistrationPrefix* keyboardRegistration __asm__("keyboardRegistration");
#endif

// The original init relay uses an ordinary load; input polling reloads it.
inline DeviceManager*& ActionDispatcherStorage() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return actionDispatcherSlot;
#else
    return *reinterpret_cast<DeviceManager**>(NFS_AT(bss_009203B4));
#endif
}

inline DeviceManager* volatile& ActionDispatcher() {
    return ActionDispatcherStorage();
}

inline SteeringDevice* volatile& ActiveSteeringDevice() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return steeringDeviceSlot;
#else
    return *reinterpret_cast<SteeringDevice* volatile*>(NFS_AT(bss_009203C4));
#endif
}

inline DeviceRegistrationPrefix*& KeyboardRegistrationStorage() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return keyboardRegistration;
#else
    return *reinterpret_cast<DeviceRegistrationPrefix**>(0x0091f1d8u);
#endif
}

inline DeviceRegistrationPrefix* volatile& RegisteredKeyboard() {
    return KeyboardRegistrationStorage();
}

}  // namespace nfs::input
