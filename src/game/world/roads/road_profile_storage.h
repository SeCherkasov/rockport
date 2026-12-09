#pragma once

#include "core/original_data/copy.h"
#include "game/world/roads/road_lane_profile.h"

namespace nfs::copy {

// Road profiles are records with a four-byte header and fifteen lane words.
struct DefaultRoadLaneProfileStorage {
    ::nfs::world::RoadLaneProfile header;
    std::uint32_t laneWords[15];
};
static_assert(offsetof(DefaultRoadLaneProfileStorage, header) == 0x00);
static_assert(offsetof(DefaultRoadLaneProfileStorage, laneWords) == 0x04);
static_assert(sizeof(DefaultRoadLaneProfileStorage) == 0x40);

extern DefaultRoadLaneProfileStorage defaultRoadLaneProfile __asm__("defaultRoadLaneProfile");
extern float roadSegmentLengthScale __asm__("roadSegmentLengthScale");
extern NFS_COPY_READONLY float roadDirectionReverseByteScale __asm__("roadDirectionReverseByteScale");

namespace raw {
extern unsigned char defaultRoadLaneProfile[] __asm__("defaultRoadLaneProfile");
extern unsigned char roadSegmentLengthScale[] __asm__("roadSegmentLengthScale");
extern unsigned char roadDirectionReverseByteScale[] __asm__("roadDirectionReverseByteScale");
}

namespace at {
inline constexpr unsigned defaultRoadLaneProfile = 0x009B3830u;
inline constexpr unsigned roadSegmentLengthScale = 0x009B3A14u;
inline constexpr unsigned roadDirectionReverseByteScale = 0x008B5B30u;
}

}  // namespace nfs::copy
