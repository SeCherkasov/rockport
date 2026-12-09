#pragma once
#include "game/world/roads/road_sampling.h"
namespace nfs::world {
struct WRoadNav;
// Grid scalars use the original first 32 bytes. Cell pointer publication is
// native; each cell retains its packed count/relative offset/key array.
struct RoadNearbySource {
    const void* (*grid)(void*);
    const unsigned char* (*cell)(void*, const void* grid, unsigned index);
    int (*segmentCount)(void*);
};
int FindNearestRoadSegment(const RoadSamplingSource&, const RoadNearbySource&, const WRoadNav&,
                           const float* position, const float* heading, float weight, float* point,
                           float* progress);
} // namespace nfs::world
