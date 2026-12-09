#pragma once

#include <cstddef>

namespace nfs::world {

// RegionLoader, as its methods read it. Offsets are from the bodies at
// 0x00664250, 0x00666AA0; the size is not known (no constructor read).
struct RegionLoader {
    unsigned char pad_0[0x4];
    unsigned field_4;
    void* field_8;
    void* field_c;
    void* field_10;
    void* field_14;
};
static_assert(offsetof(RegionLoader, field_4) == 0x4);
static_assert(offsetof(RegionLoader, field_8) == 0x8);
static_assert(offsetof(RegionLoader, field_c) == 0xc);
static_assert(offsetof(RegionLoader, field_10) == 0x10);
static_assert(offsetof(RegionLoader, field_14) == 0x14);

}  // namespace nfs::world
