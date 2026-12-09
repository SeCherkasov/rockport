#include "game/world/roads/road_network.h"
#include "game/world/roads/road_network_publication.h"
#include "game/world/roads/road_connections.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::world {
RoadSegmentConnection* RoadNetwork::FindAttachedDirectionalSegment(
    const RoadJunction* junction, unsigned short excludingCode) {
    const unsigned count = static_cast<const volatile RoadJunction*>(junction)->connectionCount;
    if (count == 0) return nullptr;
    using Word = unsigned __attribute__((may_alias));
    const unsigned table = ::nfs::world::VolatileRoadNetwork().segments;
    for (unsigned slot = 0; slot < count; ++slot) {
        const unsigned index = junction->SegmentIndex(slot);
        auto* const segment = reinterpret_cast<RoadSegmentConnection*>(table + index * 0x16u);
        const volatile RoadSegmentConnection& observed = *segment;
        if (observed.code != excludingCode && (observed.flags & 1u) == 0) {
            return segment;
        }
    }
    return nullptr;
}
} // namespace nfs::world
NFS_BIND_CODE(0x00766680, nfs::world::RoadNetwork::FindAttachedDirectionalSegment);
NFS_DIAGNOSTIC_CODE(0x00766680, nfs::world::RoadNetwork::FindAttachedDirectionalSegment);
