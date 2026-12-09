#pragma once

#include <cstddef>

namespace nfs::world {

// TrackPathZone, as its methods read it. Offsets are from the bodies at
// 0x00723330; the size is not known (no allocation site read).
struct __attribute__((packed, may_alias)) TrackPathZone {
    unsigned kind;
    unsigned char unk_04[0x16];
    unsigned short visitInfo;
    unsigned char unk_1c[0x24];
    short field_40;
    short recordBytes;
    float field_44;
};

static_assert(offsetof(TrackPathZone, kind) == 0);
static_assert(offsetof(TrackPathZone, visitInfo) == 0x1a);
static_assert(offsetof(TrackPathZone, recordBytes) == 0x42);
static_assert(offsetof(TrackPathZone, field_40) == 0x40);
static_assert(offsetof(TrackPathZone, field_44) == 0x44);

}  // namespace nfs::world
