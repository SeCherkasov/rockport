#include "core/field.h"
#include "game/world/roads/road_network_publication.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/world/roads/road_segment_queries.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::world {
}  // namespace nfs::world



// SegmentIntersect, zWorld2.obj.

namespace nfs::world {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x0077B960, 39 bytes. The intersection of a point with the segment of
// the given index in the table at 0x009B38C0 (0x16 bytes each):
// WRoadNetwork::GetSegmentPointIntersect 0x00774150: four stack words,
// incoming ECX unused, ret 0x10, wide ST(0) answer. This wrapper has
// the same stdcall boundary and only changes the segment index argument.
long double NFS_STDCALL SegmentIntersect_77b960(unsigned index,
                                                 const float* point,
                                                 float* out, int clamp) {
    const unsigned short* const segment =
        reinterpret_cast<const unsigned short*>(
            reinterpret_cast<unsigned char*>(::nfs::world::PublishedRoadNetwork().segments) + index * 0x16);
    return RoadSegmentQueries::ProjectSegment(segment, point, out,
                                               static_cast<unsigned>(clamp));
}

}  // namespace nfs::world

NFS_BIND_CODE(0x0077b960, nfs::world::SegmentIntersect_77b960);
NFS_DIAGNOSTIC_CODE(0x0077b960, nfs::world::SegmentIntersect_77b960);
