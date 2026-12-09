#pragma once

#include "core/original.h"
#include "game/input/original_data/objects.h"

namespace nfs::input::device_classification {

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern unsigned secondaryDrivingDevice __asm__("secondaryDrivingDevice");
extern unsigned secondaryGamepad __asm__("secondaryGamepad");
#endif

// The two enumerated channels occupy independently linked words.
inline volatile unsigned& Driving(unsigned channel) {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    const auto address = NFS_AT(bss_0093CC58) + channel * sizeof(unsigned);
#else
    if (channel != 0) return secondaryDrivingDevice;
    const auto address = NFS_AT(bss_0093CC58);
#endif
    return *reinterpret_cast<volatile unsigned*>(address);
}

inline volatile unsigned& Gamepad(unsigned channel) {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    const auto address = NFS_AT(bss_0093D904) + channel * sizeof(unsigned);
#else
    if (channel != 0) return secondaryGamepad;
    const auto address = NFS_AT(bss_0093D904);
#endif
    return *reinterpret_cast<volatile unsigned*>(address);
}

}  // namespace nfs::input::device_classification
