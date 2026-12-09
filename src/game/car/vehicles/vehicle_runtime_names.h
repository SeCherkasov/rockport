#pragma once

#include "core/original_data/copy.h"
#include "core/original_data/location.h"

namespace nfs::copy::raw {
extern unsigned char suspensionSimpleFactoryName[] __asm__("suspensionSimpleFactoryName");
extern unsigned char physicsTaskName[] __asm__("physicsTaskName");
extern unsigned char pVehicleFactoryName[] __asm__("pVehicleFactoryName");
extern unsigned char vehicleFxTaskName[] __asm__("vehicleFxTaskName");
extern unsigned char fifthWheelHitchName[] __asm__("fifthWheelHitchName");
}  // namespace nfs::copy::raw

namespace nfs::copy::at {
inline constexpr unsigned suspensionSimpleFactoryName = 0x0089169cu;
inline constexpr unsigned physicsTaskName = 0x008918c0u;
inline constexpr unsigned pVehicleFactoryName = 0x0089121cu;
}  // namespace nfs::copy::at

namespace nfs::car {

struct SuspensionSimpleFactoryName {
    char text[17];
    unsigned char unk_11[3];
};
static_assert(sizeof(SuspensionSimpleFactoryName) == 0x14);
using PhysicsTaskName = char[8];

using PVehicleFactoryName = char[12];

using VehicleFxTaskName = char[4];
using FifthWheelHitchName = char[12];

inline constexpr copy::Location<copy::raw::vehicleFxTaskName, 0, 0x008aaa1cu>
    kVehicleFxTaskName{};
inline constexpr copy::Location<copy::raw::fifthWheelHitchName, 0, 0x008ab38cu>
    kFifthWheelHitchName{};

}  // namespace nfs::car
