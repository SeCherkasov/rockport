#pragma once
#include "game/world/roads/road_profile_queries.h"
namespace nfs::world {
// Borrowed navigator fields. The same calculation publishes into WRoadNav's
// original fields and into native navigator storage without packed pointers.
struct RoadPlacementView {
    short* segmentIndex;
    unsigned char* initialized;
    unsigned char* placementFlag;
    unsigned char* segmentEnd;
    signed char* lane;
    signed char* requestedLane;
    float* progress;
    float* direction;
    float* nearEnd;
    float* farEnd;
    float* laneOffset;
    float* laneTarget;
    float* laneStart;
};
struct RoadPlacementWidths {
    const unsigned char* segment;
    unsigned nearWord;
    unsigned farWord;
};
// 777AB0..777C91: orientation, endpoint publication and interpolated lane width.
RoadPlacementWidths PlaceRoadNavigatorSegment(const RoadProfileSource&, RoadPlacementView, short segment,
                                              signed char lane, float progress);
void RoadSegmentDirection(const RoadRecordSource&, const void* segment, float* output);
} // namespace nfs::world
