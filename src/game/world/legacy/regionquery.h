#pragma once

#include <cstddef>

namespace nfs::world {

// RegionQuery, as its methods read it. Offsets are from the bodies at
// 0x0072A170; the size is not known (no constructor read).
struct RegionQuery {
    float field_0;
    float field_4;
    float field_8;
    float field_c;
    float field_10;
};

static_assert(offsetof(RegionQuery, field_0) == 0x0);
static_assert(offsetof(RegionQuery, field_4) == 0x4);
static_assert(offsetof(RegionQuery, field_8) == 0x8);
static_assert(offsetof(RegionQuery, field_c) == 0xc);
static_assert(offsetof(RegionQuery, field_10) == 0x10);

}  // namespace nfs::world
