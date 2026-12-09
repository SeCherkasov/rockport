#pragma once

#include "core/original.h"
#include "core/original_data/location.h"
#include <cstddef>

namespace nfs::physics {

struct SweepEndpoint;

// Both registries store the Z root before the X root in the original.
struct SweepRoots {
    SweepEndpoint* zRoot;
    SweepEndpoint* xRoot;
};
static_assert(sizeof(SweepRoots) == 8);
static_assert(offsetof(SweepRoots, zRoot) == 0);
static_assert(offsetof(SweepRoots, xRoot) == 4);

extern SweepRoots avoidanceSweepRoots __asm__("avoidanceSweepRoots");
extern SweepRoots vehicleSweepRoots __asm__("vehicleSweepRoots");

inline SweepRoots& AvoidanceSweepRoots() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return avoidanceSweepRoots;
#else
    return *reinterpret_cast<SweepRoots*>(NFS_DATA(0x0090D8F0u));
#endif
}

inline SweepRoots& VehicleSweepRoots() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return vehicleSweepRoots;
#else
    return *reinterpret_cast<SweepRoots*>(NFS_DATA(0x009383A0u));
#endif
}

}  // namespace nfs::physics

namespace nfs::copy::raw {
extern unsigned char vehicleSweepRoots[] __asm__("vehicleSweepRoots");
}

namespace nfs::copy::at {
inline constexpr unsigned vehicleSweepRoots = 0x009383A0u;
}
