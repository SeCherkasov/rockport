#pragma once

namespace nfs::input {

class DeviceManager;

namespace detail {

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
struct DeviceManagerPublication {
    DeviceManager* current;
    unsigned joystickSerial;
};

inline constinit volatile DeviceManagerPublication deviceManagerPublication{};
#endif

inline DeviceManager* volatile& PublishedDeviceManager() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return deviceManagerPublication.current;
#else
    return *reinterpret_cast<DeviceManager* volatile*>(0x009bb410u);
#endif
}

inline volatile unsigned& JoystickSerial() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return deviceManagerPublication.joystickSerial;
#else
    return *reinterpret_cast<volatile unsigned*>(0x009bb418u);
#endif
}

}  // namespace detail
}  // namespace nfs::input
