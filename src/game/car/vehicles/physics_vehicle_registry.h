#pragma once

#include "game/car/vehicles/pvehicle.h"

namespace nfs::car {

namespace detail {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern containers::RingLinks physicsVehicleRegistry;
#endif
}  // namespace detail

inline __attribute__((always_inline)) containers::RingLinks& PhysicsVehicleRegistry() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return detail::physicsVehicleRegistry;
#else
    return *reinterpret_cast<containers::RingLinks*>(0x0092c510u);
#endif
}

// The caller has already excluded the sentinel. A null hook stays null.
inline PVehicle* PhysicsVehicleFromRegistryLink(void* link) {
    const auto address = reinterpret_cast<unsigned>(link);
    return reinterpret_cast<PVehicle*>(
        address ? address - offsetof(PVehicle, physicsRegistryLink) : 0u);
}

}  // namespace nfs::car
