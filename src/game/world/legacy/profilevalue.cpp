#include "game/world/roads/road_segment_profiles.h"
#include "game/world/original_data/objects.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::world {
}  // namespace nfs::world



// ProfileValue, zWorld2.obj.

namespace nfs::world {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x0076D960, 96 bytes. Interpolated profile value of a road segment: the
// two profiles of the segment (0x00765450, stdcall, segment and a pair
// out) give the signed 14-bit fields (bits 4..17) of their words at
// index+1; each is scaled by the float at 0x009B3A68 and the answer is
// first + (second - first) * t, left wide on the coprocessor. Stdcall,
// `ret 0xc`.

long double NFS_STDCALL ProfileValue_76d960(const void* segment, int index,
                                            float t) {
    void* pair[2];
    RoadSegmentProfiles::Resolve(segment, reinterpret_cast<RoadLaneProfile**>(pair));
    const int first =
        static_cast<int>(static_cast<const unsigned*>(pair[0])[index + 1]
                         << 14) >>
        18;
    const int second =
        static_cast<int>(static_cast<const unsigned*>(pair[1])[index + 1]
                         << 14) >>
        18;
    const long double low =
        static_cast<long double>(first) * NFS_OBJ(roadLaneProfileScale);
    const long double high =
        static_cast<long double>(second) * NFS_OBJ(roadLaneProfileScale);
    return low + (high - low) * t;
}

}  // namespace nfs::world

NFS_BIND_CODE(0x0076d960, nfs::world::ProfileValue_76d960);
NFS_DIAGNOSTIC_CODE(0x0076d960, nfs::world::ProfileValue_76d960);
