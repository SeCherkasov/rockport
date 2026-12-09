#pragma once

#include <cstddef>

namespace nfs::frontend {

// Observed world-map item prefix (base dispatch 0x0089C344).
// Fields at +0x0, +0x10, +0x14, +0x20, +0x24, +0x28, +0x2C, +0x30, +0x34 are
// from the bodies at 0x0052F500 (their `this` traced to this class in the
// original: constructor, table slot or caller).
struct MapItem {
    unsigned field_0;
    unsigned char pad_4[0x8];
    void* field_c;
    unsigned field_10;
    unsigned field_14;
    unsigned char pad_18[0x8];
    unsigned field_20;
    unsigned field_24;
    unsigned field_28;
    unsigned field_2c;
    unsigned field_30;
    unsigned char field_34;
};
static_assert(offsetof(MapItem, field_0) == 0x0);
static_assert(offsetof(MapItem, field_c) == 0xc);
static_assert(offsetof(MapItem, field_10) == 0x10);
static_assert(offsetof(MapItem, field_14) == 0x14);
static_assert(offsetof(MapItem, field_20) == 0x20);
static_assert(offsetof(MapItem, field_24) == 0x24);
static_assert(offsetof(MapItem, field_28) == 0x28);
static_assert(offsetof(MapItem, field_2c) == 0x2c);
static_assert(offsetof(MapItem, field_30) == 0x30);
static_assert(offsetof(MapItem, field_34) == 0x34);

}  // namespace nfs::frontend
