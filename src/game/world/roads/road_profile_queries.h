#pragma once
#include "game/world/roads/road_projection.h"
#include "game/world/roads/road_lane_profile.h"
namespace nfs::world {
struct RoadProfileSource {
    RoadRecordSource records;
    const unsigned char* (*profiles)(void*);
    RoadLaneProfile* fallback;
    float (*laneScale)(void*);
    float (*lengthScale)(void*);
};
// 765450/76D900/76DEA0, with native table references and original packed strides.
unsigned char ResolveRoadProfiles(const RoadProfileSource&, const void* segment, RoadLaneProfile** output);
math::Calculation InterpolateRoadUpper(const RoadProfileSource&, const void* segment, int lane, float amount);
math::Calculation RoadSegmentLength(const RoadProfileSource&, int segmentIndex);
} // namespace nfs::world
