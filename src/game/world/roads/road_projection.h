#pragma once

#include "game/math/calculation.h"

namespace nfs::world {
// 76DF10: borrowed F32 endpoint/point triples, output may overlap an input.
// The wide return is ST(0) on i686 and binary64 on both native ABIs.
math::Calculation ProjectRoadLine(const float* start, const float* end, const float* point, float* output,
                                  unsigned clampWord);

// The live source owns publication policy. Packed records retain their
// original 0x20-byte node and 0x16-byte segment strides; addresses are native.
struct RoadRecordSource {
    void* context;
    const unsigned char* (*nodes)(void*);
    const unsigned char* (*segments)(void*);
};
struct RoadPathSource {
    void* context;
    const unsigned short* (*entries)(void*);
    int (*count)(void*);
};
struct RoadPathSelection {
    int index;
    float squaredDistance;
    float parameter;
    unsigned point[3];
};
static_assert(sizeof(RoadPathSelection) == 24);
math::Calculation ProjectRoadSegment(const RoadRecordSource& source, const unsigned short* segment,
                                     const float* point, float* output, unsigned clampWord);
// 777F50..77806C: chooses the path segment before the spline/tangent handoff.
// Path pointer, count and table providers are reread at the original boundaries.
bool SelectClosestRoadPath(const RoadRecordSource& records, const RoadPathSource& path, const float* point,
                           RoadPathSelection& selection);
} // namespace nfs::world
