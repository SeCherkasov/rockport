#pragma once

#include <cstddef>

namespace nfs::camera {

// tCubic1D, as its methods read it. Offsets and types are from the bodies
// at 0x00467A30, 0x006512A0, 0x006512F0, 0x006513C0; the size is not
// proven, so it is not asserted.
struct tCubic1D {
    float field_0;
    float field_4;
    float field_8;
    float field_c;
    float field_10;
    float field_14;
    float field_18;
    float field_1c;
    float field_20;
    float field_24;
    unsigned short field_28;
};

static_assert(offsetof(tCubic1D, field_0) == 0x0);
static_assert(offsetof(tCubic1D, field_4) == 0x4);
static_assert(offsetof(tCubic1D, field_8) == 0x8);
static_assert(offsetof(tCubic1D, field_c) == 0xc);
static_assert(offsetof(tCubic1D, field_10) == 0x10);
static_assert(offsetof(tCubic1D, field_14) == 0x14);
static_assert(offsetof(tCubic1D, field_18) == 0x18);
static_assert(offsetof(tCubic1D, field_1c) == 0x1c);
static_assert(offsetof(tCubic1D, field_20) == 0x20);
static_assert(offsetof(tCubic1D, field_24) == 0x24);
static_assert(offsetof(tCubic1D, field_28) == 0x28);

}  // namespace nfs::camera
