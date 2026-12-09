#pragma once

#include "game/world/roads/road_segment_geometry.h"

namespace nfs::world {

// Only the prefix observed by the spline queries, not a complete record.
struct RoadSplineSegmentPrefix {
    RoadSegmentGeometryPrefix geometry;
    unsigned char unk_06[5];
    unsigned char flags;
};

class RoadSplineSampling final {
public:
    static void* ReleaseCurveCache();
    static void* ReleaseTangentCache();
    static void* ReleaseSegmentTangentCache();

    // Raw amount words avoid an extra caller-side x87 load/store.
    static RoadNodePositionPrefix* NFS_STDCALL EvaluateCurve(
        const RoadNodePositionPrefix* start, const RoadNodePositionPrefix* end,
        const RoadSplineSegmentPrefix* segment, unsigned amountWord,
        RoadNodePositionPrefix* output);
    static void NFS_STDCALL SamplePointAndTangent(
        const RoadSplineSegmentPrefix* segment, unsigned amountWord,
        RoadNodePositionPrefix* point, RoadNodePositionPrefix* tangent);

    static void NFS_STDCALL SegmentPointAndTangent(
        const RoadNodePositionPrefix* start, const RoadNodePositionPrefix* end,
        const RoadSplineSegmentPrefix* segment, unsigned amountWord,
        RoadNodePositionPrefix* point, RoadNodePositionPrefix* tangent);

private:
    static RoadNodePositionPrefix* NFS_STDCALL EvaluateCurveArguments(
        const volatile unsigned* words);
    static void NFS_STDCALL SamplePointAndTangentArguments(
        const volatile unsigned* words);
    static void NFS_STDCALL SegmentPointAndTangentArguments(
        const volatile unsigned* words);
};

static_assert(offsetof(RoadSplineSegmentPrefix, geometry) == 0);
static_assert(offsetof(RoadSplineSegmentPrefix, flags) == 0xb);
static_assert(sizeof(RoadSplineSegmentPrefix) == 0xc);

} // namespace nfs::world
