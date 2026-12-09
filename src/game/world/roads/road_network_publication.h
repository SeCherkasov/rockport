#pragma once

#include <cstddef>

namespace nfs::world {

// The loader publishes 32-bit payload addresses. Several consumers add
// record offsets in the unsigned address domain before testing the result.
struct RoadNetworkPublication {
    unsigned bookkeeping;
    unsigned profiles;
    unsigned nodes;
    unsigned segments;
    unsigned unk_10;
    unsigned roads;
};
static_assert(offsetof(RoadNetworkPublication, bookkeeping) == 0x00);
static_assert(offsetof(RoadNetworkPublication, profiles) == 0x04);
static_assert(offsetof(RoadNetworkPublication, nodes) == 0x08);
static_assert(offsetof(RoadNetworkPublication, segments) == 0x0c);
static_assert(offsetof(RoadNetworkPublication, roads) == 0x14);
static_assert(sizeof(RoadNetworkPublication) == 0x18);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
namespace detail {
extern RoadNetworkPublication roadNetworkPublication
    __asm__("nfs_world_road_network_publication");
}  // namespace detail
#endif

inline __attribute__((always_inline)) RoadNetworkPublication& PublishedRoadNetwork() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return detail::roadNetworkPublication;
#else
    return *reinterpret_cast<RoadNetworkPublication*>(0x009b38b4u);
#endif
}

inline __attribute__((always_inline)) volatile RoadNetworkPublication& VolatileRoadNetwork() {
    return PublishedRoadNetwork();
}

}  // namespace nfs::world
