#include "game/world/roads/road_segment_profiles.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::world {
}  // namespace nfs::world



namespace nfs::ai {

namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x00765450 WRoadNetwork::GetSegmentProfiles: ret 0x8, never reads ecx
// (the original still hands it the network at 0x009B38B4).

int CountTrafficLanes_76dd30(const unsigned char* profile) {
    int lanes = 0;
    const unsigned* lane = reinterpret_cast<const unsigned*>(profile + 4);
    for (int count = profile[0]; count > 0; --count, ++lane) {
        if ((*lane & 0xfu) == 1u) {
            ++lanes;
        }
    }
    return lanes;
}

// 0x0076DD30, 111 bytes. WRoadNetwork::GetSegmentNumTrafficLanes: the
// larger count of traffic lanes (low nibble 1) over the segment's two
// end profiles. Never reads ecx. thiscall, ret 0x4.
int NFS_THISCALL GetSegmentNumTrafficLanes_76dd30(void*,
                                                  const void* segment) {
    ::nfs::world::RoadLaneProfile* ends[2];
    ::nfs::world::RoadSegmentProfiles::Resolve(segment, ends);
    const int first = CountTrafficLanes_76dd30(
        reinterpret_cast<const unsigned char*>(ends[0]));
    const int second = CountTrafficLanes_76dd30(
        reinterpret_cast<const unsigned char*>(ends[1]));
    return first > second ? first : second;
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x0076dd30, nfs::ai::GetSegmentNumTrafficLanes_76dd30);
NFS_DIAGNOSTIC_CODE(0x0076dd30, nfs::ai::GetSegmentNumTrafficLanes_76dd30);
