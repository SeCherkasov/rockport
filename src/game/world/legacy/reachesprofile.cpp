#include "game/world/roads/road_segment_profiles.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::world {
}  // namespace nfs::world



// ReachesProfile, zWorld2.obj.

namespace nfs::world {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x007654D0, 49 bytes. Whether the value reaches the second byte of the
// profile of a segment (WRoadNetwork::GetSegmentProfiles 0x00765450,
// stdcall; the original loads the network 0x009B38B4 into ecx, which the
// callee overwrites at once): signed `setge`. stdcall, `ret 0x8`.
// The callee fills a pair of pointers (`[eax+0x4]` at 0x007654A5) and the
// original reserves eight bytes for it (`sub esp,0x8`); a single slot put
// the second end on our return address.

bool NFS_STDCALL ReachesProfile_7654d0(const void* segment, int value) {
    void* profiles[2];
    RoadSegmentProfiles::Resolve(segment, reinterpret_cast<RoadLaneProfile**>(profiles));
    return value >= static_cast<int>(At<unsigned char>(profiles[0], 0x1));
}

}  // namespace nfs::world

NFS_BIND_CODE(0x007654d0, nfs::world::ReachesProfile_7654d0);
NFS_DIAGNOSTIC_CODE(0x007654d0, nfs::world::ReachesProfile_7654d0);
