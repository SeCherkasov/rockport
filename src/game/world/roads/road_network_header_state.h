#pragma once

#include <cstddef>

namespace nfs::world {

// The RNhd counters and byte totals are published in order by 0x00789980.
struct RoadNetworkHeaderCounts {
    unsigned profiles;
    unsigned segments;
    unsigned char spawnCandidateScanEnabled;
    unsigned char unk_09[3];
    unsigned nodes;
    unsigned roads;
    unsigned auxiliary;
};
struct RoadNetworkHeaderSizes {
    unsigned roads;
    unsigned nodes;
    unsigned auxiliary;
    unsigned segments;
    unsigned profiles;
    unsigned total;
};
struct RoadNetworkHeaderState {
    RoadNetworkHeaderCounts counts;
    RoadNetworkHeaderSizes sizes;
};
static_assert(sizeof(RoadNetworkHeaderCounts) == 0x18);
static_assert(offsetof(RoadNetworkHeaderCounts, segments) == 0x4);
static_assert(offsetof(RoadNetworkHeaderCounts, spawnCandidateScanEnabled) == 0x8);
static_assert(offsetof(RoadNetworkHeaderCounts, nodes) == 0xc);
static_assert(offsetof(RoadNetworkHeaderCounts, roads) == 0x10);
static_assert(offsetof(RoadNetworkHeaderCounts, auxiliary) == 0x14);
static_assert(sizeof(RoadNetworkHeaderSizes) == 0x18);
static_assert(offsetof(RoadNetworkHeaderSizes, total) == 0x14);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
namespace detail {
extern RoadNetworkHeaderState publishedRoadNetworkHeader;
}
#endif

__attribute__((always_inline)) inline RoadNetworkHeaderCounts& PublishedRoadNetworkCounts() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return detail::publishedRoadNetworkHeader.counts;
#else
    return *reinterpret_cast<RoadNetworkHeaderCounts*>(0x009b3870u);
#endif
}

__attribute__((always_inline)) inline const volatile RoadNetworkHeaderCounts& ReadPublishedRoadNetworkCounts() {
    return PublishedRoadNetworkCounts();
}

__attribute__((always_inline)) inline RoadNetworkHeaderSizes& PublishedRoadNetworkSizes() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return detail::publishedRoadNetworkHeader.sizes;
#else
    return *reinterpret_cast<RoadNetworkHeaderSizes*>(0x009b38d0u);
#endif
}

// LookupChained (0x00766137/0x0076616A) reads the low halves with
// different signs. Keep the reads narrow instead of loading whole words.
static_assert(__BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__);
__attribute__((always_inline)) inline unsigned short PublishedSegmentCountLow() {
    using Half = unsigned short __attribute__((may_alias));
    return *reinterpret_cast<const Half*>(&PublishedRoadNetworkCounts().segments);
}
__attribute__((always_inline)) inline short PublishedRoadCountLow() {
    using Half = short __attribute__((may_alias));
    return *reinterpret_cast<const Half*>(&PublishedRoadNetworkCounts().roads);
}

} // namespace nfs::world
