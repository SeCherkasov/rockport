#pragma once
#include "core/original.h"
#include "game/world/roads/road_profile_queries.h"
#include "game/world/roads/road_lane_profile.h"

namespace nfs::world {
RoadProfileSource LegacyRoadProfiles();
// Resolves segment endpoints against the published node/profile tables.
class RoadSegmentProfiles final {
public:
    static unsigned char NFS_STDCALL Resolve(const void* segment,
                                             RoadLaneProfile** output);
    static long double NFS_STDCALL InterpolateUpper(const void* segment,
                                                    int lane, float amount);
    static long double NFS_STDCALL SegmentLength(int segmentIndex);
private:
    using ArgumentWord = unsigned __attribute__((may_alias));
    static long double NFS_STDCALL InterpolateArguments(volatile ArgumentWord* words);
    static long double NFS_STDCALL LengthArguments(volatile ArgumentWord* words);
};
} // namespace nfs::world
