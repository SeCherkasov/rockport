#pragma once

#include "game/containers/policy_array.h"
#include "game/physics/broadphase/sweep.h"

namespace nfs::copy {

template <unsigned Capacity>
struct VehiclePointerRegistry {
    array::Array descriptor;
    unsigned inlineEntries[Capacity];
};

using TriggerBodyRegistry = VehiclePointerRegistry<160>;
using WorldModelRegistry = VehiclePointerRegistry<2296>;

struct VehicleBroadphaseRegistry {
    VehiclePointerRegistry<160> owners;
    physics::SweepBox cells[64];
};

static_assert(sizeof(TriggerBodyRegistry) == 0x290);
static_assert(sizeof(WorldModelRegistry) == 0x23f0);
static_assert(sizeof(VehicleBroadphaseRegistry) == 0x1d90);
static_assert(offsetof(VehicleBroadphaseRegistry, cells) == 0x290);
static_assert(offsetof(TriggerBodyRegistry, inlineEntries) == 0x10);

extern TriggerBodyRegistry triggerBodyRegistry __asm__("triggerBodyRegistry");
extern WorldModelRegistry worldModelRegistry __asm__("worldModelRegistry");
extern VehicleBroadphaseRegistry vehicleBroadphaseRegistry __asm__("vehicleBroadphaseRegistry");

namespace raw {
extern unsigned char triggerBodyRegistry[] __asm__("triggerBodyRegistry");
extern unsigned char worldModelRegistry[] __asm__("worldModelRegistry");
extern unsigned char vehicleBroadphaseRegistry[] __asm__("vehicleBroadphaseRegistry");
}  // namespace raw

namespace at {
inline constexpr unsigned triggerBodyRegistry = 0x0092d0d8u;
inline constexpr unsigned worldModelRegistry = 0x0092d938u;
inline constexpr unsigned vehicleBroadphaseRegistry = 0x009357b8u;
}  // namespace at
}  // namespace nfs::copy
