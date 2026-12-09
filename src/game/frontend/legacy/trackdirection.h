#pragma once

#include <cstddef>

namespace nfs::frontend {

// TrackDirection, as its methods read it. Offsets are from the bodies at
// 0x007AC4F0, 0x007AC580; the size is not known (no allocation site read).
struct TrackDirection {
    unsigned char pad_0[0x2a];
    unsigned char field_2a;
    unsigned char pad_2b[0x1];
    void* field_2c;
    void* field_30;
};

static_assert(offsetof(TrackDirection, field_2a) == 0x2a);
static_assert(offsetof(TrackDirection, field_2c) == 0x2c);
static_assert(offsetof(TrackDirection, field_30) == 0x30);

}  // namespace nfs::frontend
