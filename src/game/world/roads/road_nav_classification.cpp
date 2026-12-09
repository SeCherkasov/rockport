#include "game/world/roads/wroadnav.h"
#include "game/world/roads/road_network_publication.h"
#include "game/world/roads/road_network.h"
#include "game/world/roads/road_connections.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::world {

RoadSegmentConnection* WRoadNav::ResolveCurrentRoad() {
    const volatile WRoadNav& observed = *this;
    if (observed.field_50 == 0) return nullptr;
    const int index = observed.segmentIndex;
    const unsigned table = ::nfs::world::VolatileRoadNetwork().segments;
    auto* const segment = reinterpret_cast<RoadSegmentConnection*>(
        table + static_cast<unsigned>(index) * 0x16u);
    if ((static_cast<const volatile RoadSegmentConnection*>(segment)->flags & 1u) == 0) {
        return segment;
    }
    const int end = static_cast<signed char>(observed.segmentEnd);
    const unsigned nodes = ::nfs::world::VolatileRoadNetwork().nodes;
    const unsigned node = segment->EndNode(end);
    return RoadNetwork::FindAttachedDirectionalSegment(
        reinterpret_cast<const RoadJunction*>(nodes + (node << 5)),
        static_cast<unsigned short>(index));
}

bool WRoadNav::IsOnLegalRoad() {
    const RoadSegmentConnection* const segment = ResolveCurrentRoad();
    return segment != nullptr
        && (static_cast<const volatile RoadSegmentConnection*>(segment)->flags & 2u) == 0;
}
bool WRoadNav::IsOnFlaggedRoad() {
    const RoadSegmentConnection* const segment = ResolveCurrentRoad();
    return segment != nullptr
        && (static_cast<const volatile RoadSegmentConnection*>(segment)->flags & 0x80u) != 0;
}

// The native predicates promise AL; the early invalid-navigation path leaves
// the upper EAX bytes unspecified. No stack arguments or numeric transport.
bool NFS_THISCALL IsOnLegalRoad_76fe90(WRoadNav* navigator) {
    return navigator->IsOnLegalRoad();
}
bool NFS_THISCALL IsOnFlaggedRoad_76fd70(WRoadNav* navigator) {
    return navigator->IsOnFlaggedRoad();
}
} // namespace nfs::world
NFS_BIND_CODE(0x0076fe90, nfs::world::IsOnLegalRoad_76fe90);
NFS_DIAGNOSTIC_CODE(0x0076fe90, nfs::world::IsOnLegalRoad_76fe90);
NFS_BIND_CODE(0x0076fd70, nfs::world::IsOnFlaggedRoad_76fd70);
NFS_DIAGNOSTIC_CODE(0x0076fd70, nfs::world::IsOnFlaggedRoad_76fd70);
