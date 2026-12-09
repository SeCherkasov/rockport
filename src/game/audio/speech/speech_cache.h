#pragma once

#include <cstddef>

namespace nfs::audio {

// Speech::Cache, as its methods read it. Offsets are from the bodies at
// 0x0070F500 and the constructor 0x0070D1A0, bound to 0x009922C8
// by 0x008892E5. The slot allocation remains dynamic (capacity * 16).
// The fields at +0x1C, +0x20, +0x24, +0x28 are from the bodies at
// 0x00705980, 0x00705D50, 0x00708AE0, 0x0070B2B0, 0x0070E880.
struct Speech_Cache {
    const void* field_0;
    void* field_4;
    void* field_8;
    unsigned field_c;
    int field_10;
    void* field_14;
    const void* field_18;
    unsigned char* field_1c;
    unsigned field_20;
    unsigned field_24;
    unsigned field_28;
};
// +00/+18 receive the two vtables at 0x0070D1C6/0x0070D1DC.
static_assert(offsetof(Speech_Cache, field_0) == 0x0);
static_assert(offsetof(Speech_Cache, field_18) == 0x18);
static_assert(offsetof(Speech_Cache, field_4) == 0x4);
static_assert(offsetof(Speech_Cache, field_8) == 0x8);
static_assert(offsetof(Speech_Cache, field_c) == 0xc);
static_assert(offsetof(Speech_Cache, field_10) == 0x10);
static_assert(offsetof(Speech_Cache, field_14) == 0x14);
static_assert(offsetof(Speech_Cache, field_1c) == 0x1c);
static_assert(offsetof(Speech_Cache, field_20) == 0x20);
static_assert(offsetof(Speech_Cache, field_24) == 0x24);
static_assert(offsetof(Speech_Cache, field_28) == 0x28);

}  // namespace nfs::audio
