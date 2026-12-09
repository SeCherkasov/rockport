#pragma once

#include <cstddef>
#include <cstdint>

namespace nfs::world {

// 0x00730460 walks boundary nodes by +0 and signed WORD identifiers +8.
// 0x007247E0 reads the point count as a signed BYTE and passes the two
// bounds to 0x0045F9F0, which reads both coordinates as float DWORDs.
// The variable point payload starts at +0x24; this prefix is no count bound.
struct TrackStreamerBoundaryPoint {
    float field_00;
    float field_04;
};
struct TrackStreamerBoundaryPrefix {
    void* next;
    uint8_t unk_04[4];
    int16_t identifier;
    int8_t point_count;
    uint8_t unk_0b;
    TrackStreamerBoundaryPoint bounds_min;
    TrackStreamerBoundaryPoint bounds_max;
    uint8_t unk_1c[8];
};
static_assert(sizeof(TrackStreamerBoundaryPoint) == 8);
static_assert(offsetof(TrackStreamerBoundaryPoint, field_04) == 4);
static_assert(offsetof(TrackStreamerBoundaryPrefix, identifier) == 8);
static_assert(offsetof(TrackStreamerBoundaryPrefix, point_count) == 0x0a);
static_assert(offsetof(TrackStreamerBoundaryPrefix, bounds_min) == 0x0c);
static_assert(offsetof(TrackStreamerBoundaryPrefix, bounds_max) == 0x14);
static_assert(sizeof(TrackStreamerBoundaryPrefix) == 0x24);

}  // namespace nfs::world
