#pragma once
#include "game/world/roads/road_sampling.h"
#include "game/world/roads/road_nearest_segment.h"
namespace nfs::world {
struct WRoadNav;
struct RoadContinuationBindings;
// Record lookup and the graph/cookie owners remain explicit runtime providers.
// The navigator owns placement, spline evaluation and distance arithmetic.
struct RoadNavigationBindings {
    RoadSamplingSource sampling;
    unsigned (*laneMask)(void*, unsigned laneType);
    RoadNearbySource nearby;
    const RoadContinuationBindings* continuation;
    void (*updateTrail)(WRoadNav&, unsigned thresholdWord);
    bool (*shortcutEnabled)(void*);
};
} // namespace nfs::world
