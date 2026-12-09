#pragma once
#include "game/math/calculation.h"
#include <span>
namespace nfs::world {
struct TrackBoundaryPoint { float x, y; };
struct TrackBoundaryView { std::span<const TrackBoundaryPoint> points; };
// 723330: choose the boundary edge nearest the query and publish its ends.
math::Calculation GetTrackSegmentNextTo(const TrackBoundaryView&, const float* point,
    float* first, float* second);
// 722E90: publish the boundary edge most parallel to the supplied edge.
void MostParallelTrackEdge(const TrackBoundaryView&, const float* first, const float* second,
    float* outFirst, float* outSecond);
}
