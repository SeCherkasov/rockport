#pragma once
#include "game/world/roads/road_profile_queries.h"
#include "game/math/curves/u_spline.h"
namespace nfs::world {
struct RoadSamplingSource {
    RoadProfileSource road;
    float (*controlScale)(void*, bool start);
};
void RoadControlVector(const RoadSamplingSource&, const void* segment, bool start, float* output);
void BuildRoadSpline(const RoadSamplingSource&, const void* segment, math::USpline&);
void SampleRoadCurve(const RoadSamplingSource&, const float* start, const float* end, const void* segment,
                     float amount, float* output);
void SampleRoadPoint(const RoadSamplingSource&, const void* segment, float amount, float* output);
void SampleRoadPointAndTangent(const RoadSamplingSource&, const void* segment, float amount, float* point,
                               float* tangent);
float WalkRoadSpline(const RoadSamplingSource&, const float* reference, float* moving, float* progress,
                     float span, unsigned segment);
} // namespace nfs::world
