#pragma once

#include "game/car/physics/vehicle_grid.h"

namespace nfs::car::detail {

inline constexpr unsigned rigidBodyFallbackCount = 64;
inline constexpr unsigned compactFallbackCount = 96;

struct CompactVehicleSlot {
    unsigned char storage[0x40];
};

extern RigidBodyState rigidBodyFallbackRecords[rigidBodyFallbackCount]
    __asm__("rigidBodyFallbackRecords");
extern CompactVehicleSlot compactVehicleFallbackRecords[compactFallbackCount]
    __asm__("compactVehicleFallbackRecords");

}  // namespace nfs::car::detail
