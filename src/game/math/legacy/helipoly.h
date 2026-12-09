#pragma once

#include <cstddef>

namespace nfs::math {

// HeliPoly, as its methods read it. Offsets are from the bodies at
// 0x0073D1B0; `this` is the object itself in each. The size is not known.
struct HeliPoly {
    short field_0;
    short field_2;
    short field_4;
    short field_6;
    short field_8;
    short field_a;
    short field_c;
    short field_e;
    short field_10;
};
static_assert(offsetof(HeliPoly, field_0) == 0x0);
static_assert(offsetof(HeliPoly, field_2) == 0x2);
static_assert(offsetof(HeliPoly, field_4) == 0x4);
static_assert(offsetof(HeliPoly, field_6) == 0x6);
static_assert(offsetof(HeliPoly, field_8) == 0x8);
static_assert(offsetof(HeliPoly, field_a) == 0xa);
static_assert(offsetof(HeliPoly, field_c) == 0xc);
static_assert(offsetof(HeliPoly, field_e) == 0xe);
static_assert(offsetof(HeliPoly, field_10) == 0x10);

}  // namespace nfs::math
