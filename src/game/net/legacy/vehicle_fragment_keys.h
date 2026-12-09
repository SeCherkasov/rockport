#pragma once

#include "core/original.h"

namespace nfs::copy {

struct VehicleFragmentKeyStorage {
    unsigned packetType;
    unsigned fallbackWords[2];
};
static_assert(sizeof(VehicleFragmentKeyStorage) == 0x0c);
static_assert(offsetof(VehicleFragmentKeyStorage, fallbackWords) == 4);

extern VehicleFragmentKeyStorage vehicleFragmentKeyStorage __asm__("vehicleFragmentKeyStorage");
namespace raw {
extern unsigned char vehicleFragmentKeyStorage[] __asm__("vehicleFragmentKeyStorage");
}
namespace at {
inline constexpr unsigned vehicleFragmentKeyStorage = 0x00938670u;
}

}  // namespace nfs::copy
