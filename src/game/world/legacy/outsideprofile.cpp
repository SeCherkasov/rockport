#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/world/roads/road_segment_profiles.h"
#include "game/world/original_data/objects.h"
#include "game/world/roads/road_network_publication.h"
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



// OutsideProfile, zWorld2.obj.

// zWorld2.obj: a road-navigator test against the lane profiles of its
// segment.

namespace nfs::world {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}


// One packed lane word of a profile: bits 4..17 (after `shl 0xe; sar 0x12`)
// and the top fourteen bits (`sar 0x12`), both signed, each scaled by
// 0x009B3A68, the first also by 0x008933D4, summed at full width.
inline long double Lane76fc80(unsigned word) {
    const int low = static_cast<int>(word << 14) >> 18;
    const int high = static_cast<int>(word) >> 18;
    return static_cast<long double>(low) * Global<const float>(NFS_AT(roadLaneProfileScale)) *
               Global<const float>(NFS_AT(sharedGeneralHalf)) +
           static_cast<long double>(high) * Global<const float>(NFS_AT(roadLaneProfileScale));
}

}  // namespace

// 0x0076FC80, 237 bytes. Fetches the two lane profiles of the navigator's
// segment (index +0x8E, 0x16-byte records at [0x009B38C0]) from the network
// at [0x009B38B4] (0x00765450); none and the answer is false. The side
// byte +0x8C picks the profile; side 0 takes its last lane word as the
// first bound and word 0 as the second, any other side the other way
// round (count byte at +0x00, words from +0x04). The answer is true when
// the offset +0x2C4 is not strictly below the first bound times
// 0x00890DA8 (`test ah,0x5; jp` at 0x0076FD1B) or not strictly above the
// second (`test ah,0x41; jne` at 0x0076FD5B). Thiscall, `ret`.
bool NFS_THISCALL OutsideProfile_76fc80(void* self) {
    void* profiles[2];
    unsigned char* const segment =
        reinterpret_cast<unsigned char*>(::nfs::world::PublishedRoadNetwork().segments) +
        static_cast<int>(At<short>(self, 0x8e)) * 0x16;
    if (!RoadSegmentProfiles::Resolve(segment, reinterpret_cast<RoadLaneProfile**>(profiles))) {
        return false;
    }
    const int side = At<signed char>(self, 0x8c);
    int first;
    int second;
    if (side != 0) {
        second = At<unsigned char>(profiles[side], 0x0) - 1;
        first = 0;
    } else {
        first = At<unsigned char>(profiles[0], 0x0) - 1;
        second = 0;
    }
    unsigned char* const profile = static_cast<unsigned char*>(profiles[side]);
    const float offset = At<float>(self, 0x2c4);
    const long double low =
        Lane76fc80(At<unsigned>(profile, 0x4 + first * 4)) *
        Global<const float>(NFS_AT(earlySharedFloatNegativeOne));
    if (!(low < offset)) {
        return true;
    }
    const long double high =
        Lane76fc80(At<unsigned>(profile, 0x4 + second * 4));
    if (!(high > offset)) {
        return true;
    }
    return false;
}

}  // namespace nfs::world

NFS_BIND_CODE(0x0076fc80, nfs::world::OutsideProfile_76fc80);
NFS_DIAGNOSTIC_CODE(0x0076fc80, nfs::world::OutsideProfile_76fc80);
