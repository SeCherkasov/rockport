#pragma once
#include "core/original.h"
#include "game/math/calculation.h"
#if defined(__i386__)
#define NFS_ROAD_PROJECTION_ENTRY __attribute__((naked, noipa))
#else
#define NFS_ROAD_PROJECTION_ENTRY
#endif

namespace nfs::world {
struct RoadRecordSource;
// Queries the published road-node endpoints and the segment's lane profile.
class RoadSegmentQueries final {
public:
    static int NFS_STDCALL PointOnSegment(void* segment, float amount, float* output);
    static float* NFS_STDCALL InterpolateEndpoints(const float* start,
        const float* end, void* segment, unsigned amountBits, float* output);
    static int NFS_STDCALL TrafficLaneIndex(const void* segment, int wanted);
    // 76DF10/774150: raw clamp word; i686 retains wide ST0 and the EAX reply.
    // Native segment projection takes its live road-table source explicitly.
    static math::Calculation NFS_STDCALL ProjectLine(const float* start,
        const float* end, const float* point, float* output, unsigned clampWord)
        NFS_ROAD_PROJECTION_ENTRY;
#if defined(__x86_64__)
    static math::Calculation ProjectSegment(const RoadRecordSource& source,
        const unsigned short* segment, const float* point, float* output, unsigned clampWord);
#else
    static math::Calculation NFS_STDCALL ProjectSegment(const unsigned short* segment,
        const float* point, float* output, unsigned clampWord)
        NFS_ROAD_PROJECTION_ENTRY;
#endif
private:
    struct LineProjection;
    struct SegmentProjection;
    static long double ProjectLineArguments(volatile unsigned*, LineProjection*)
        __attribute__((noipa, force_align_arg_pointer));
    static long double ProjectSegmentArguments(const volatile unsigned*, SegmentProjection*)
        __attribute__((noipa, force_align_arg_pointer));
    static math::Calculation NFS_STDCALL ProjectWithReply(const float*, const float*,
        const float*, float*, unsigned, unsigned*) NFS_ROAD_PROJECTION_ENTRY;
    using ArgumentWord = unsigned __attribute__((may_alias));
    struct __attribute__((may_alias)) PositionWords { unsigned xyz[3]; };
    static void ClampAmount(volatile ArgumentWord& amount);
    static void InterpolateStraight(const PositionWords& start,
        const PositionWords& end, const volatile ArgumentWord& amount, float* output);
    static float* NFS_STDCALL CurveRaw(const float*, const float*, void*, unsigned, float*);
    static int NFS_STDCALL PointArguments(volatile ArgumentWord* words);
    static float* NFS_STDCALL EndpointsArguments(volatile ArgumentWord* words);
    static int NFS_STDCALL LaneArguments(const volatile ArgumentWord* words);
};
} // namespace nfs::world

#undef NFS_ROAD_PROJECTION_ENTRY
