#pragma once

#include <cstddef>
#include "game/math/calculation.h"

namespace nfs::ai::cop {
#if defined(__x86_64__)
using RoadblockComparison=math::Calculation;
#else
using RoadblockComparison=long double;
#endif
struct RoadblockLayoutSelection;
struct RoadblockPart { int kind; float across, along, angle; };
struct __attribute__((may_alias)) RoadblockLayout {
    float width;
    int minimumCars;
    RoadblockPart parts[6];

    static RoadblockLayout* Select(float distance, int capacity, unsigned spikes);
private:
    friend struct RoadblockLayoutSelection;
    __attribute__((noipa, force_align_arg_pointer))
    static RoadblockLayout* FindNearest(const RoadblockLayout*, int,
        const volatile float*, volatile unsigned*, RoadblockComparison);
};
static_assert(sizeof(RoadblockPart) == 0x10);
static_assert(offsetof(RoadblockLayout, parts) == 8);
static_assert(sizeof(RoadblockLayout) == 0x68);

namespace roadblock_layout_data {

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern RoadblockLayout standard[16];
extern RoadblockLayout withSpikes[10];

inline constexpr auto standardAddress = &standard[0];
inline constexpr auto spikesAddress = &withSpikes[0];
#else
inline constexpr unsigned standardAddress = 0x008eb5e8u;
inline constexpr unsigned spikesAddress = 0x008ebc68u;
#endif

}  // namespace roadblock_layout_data

// This boundary receives the borrowed native distance/rounded-gap cells;
// the capacity and first table have already passed the nonempty gate.
struct RoadblockLayoutSelection {
    __attribute__((noipa, force_align_arg_pointer))
    static RoadblockLayout* Walk(const RoadblockLayout*, int,
        const volatile float*, volatile unsigned*, RoadblockComparison);
};
}  // namespace nfs::ai::cop
