#pragma once

#include <cstddef>
#include "core/original.h"
#include "game/math/curves/u_spline.h"

namespace nfs::world {

// Only the fields consumed by spline construction and barrier sampling.
struct RoadSegmentGeometryPrefix {
    unsigned short startNode;
    unsigned short endNode;
    unsigned short length;
};

struct RoadNodePositionPrefix {
    unsigned words[3];
};

struct RoadPlanarPoint {
    unsigned x;
    unsigned y;
};

struct RoadBarrier {
    RoadPlanarPoint ends[2];
};

// The caller-owned local spline at 76D7A0 uses the canonical spline layout.
using RoadSegmentSplineStorage = math::USpline;

class RoadSegmentGeometry final {
public:
    // Physical entries borrow their original argument cells before calling C++.
    static void NFS_STDCALL BuildSpline(const RoadSegmentGeometryPrefix* segment,
                                       RoadSegmentSplineStorage* spline);
    static unsigned char NFS_THISCALL CrossesBarrier(
        void* network, const RoadSegmentGeometryPrefix* segment,
        const RoadBarrier* barrier);

private:
    static void NFS_STDCALL BuildSplineArguments(const volatile unsigned* words);
    static unsigned char NFS_STDCALL CrossesBarrierArguments(
        const volatile unsigned* words);
};

static_assert(sizeof(unsigned) == 4 && sizeof(void*) == 4);
static_assert(offsetof(RoadSegmentGeometryPrefix, startNode) == 0);
static_assert(offsetof(RoadSegmentGeometryPrefix, endNode) == 2);
static_assert(offsetof(RoadSegmentGeometryPrefix, length) == 4);
static_assert(sizeof(RoadSegmentGeometryPrefix) == 6);
static_assert(sizeof(RoadNodePositionPrefix) == 12);
static_assert(sizeof(RoadPlanarPoint) == 8 && sizeof(RoadBarrier) == 16);
static_assert(sizeof(RoadSegmentSplineStorage) == 0x70);
static_assert(alignof(RoadSegmentSplineStorage) == 4);

} // namespace nfs::world
