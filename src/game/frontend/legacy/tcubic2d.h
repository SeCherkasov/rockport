#pragma once

#include <cstddef>

namespace nfs::frontend {

// tCubic2D, as its methods read it. Offsets are from the bodies at
// 0x0050DC80; the size is not known.
struct tCubic2D {
    unsigned field_0;
    unsigned field_4;
    unsigned field_8;
    unsigned field_c;
    unsigned field_10;
    unsigned field_14;
    unsigned field_18;
    unsigned field_1c;
    unsigned field_20;
    unsigned field_24;
    unsigned short field_28;
    unsigned short field_2a;
    unsigned field_2c;
    unsigned field_30;
    unsigned field_34;
    unsigned field_38;
    unsigned field_3c;
    unsigned field_40;
    unsigned field_44;
    unsigned field_48;
    unsigned field_4c;
    unsigned field_50;
    unsigned short field_54;
    unsigned short field_56;
};
static_assert(offsetof(tCubic2D, field_0) == 0x0);
static_assert(offsetof(tCubic2D, field_4) == 0x4);
static_assert(offsetof(tCubic2D, field_8) == 0x8);
static_assert(offsetof(tCubic2D, field_c) == 0xc);
static_assert(offsetof(tCubic2D, field_10) == 0x10);
static_assert(offsetof(tCubic2D, field_14) == 0x14);
static_assert(offsetof(tCubic2D, field_18) == 0x18);
static_assert(offsetof(tCubic2D, field_1c) == 0x1c);
static_assert(offsetof(tCubic2D, field_20) == 0x20);
static_assert(offsetof(tCubic2D, field_24) == 0x24);
static_assert(offsetof(tCubic2D, field_28) == 0x28);
static_assert(offsetof(tCubic2D, field_2a) == 0x2a);
static_assert(offsetof(tCubic2D, field_2c) == 0x2c);
static_assert(offsetof(tCubic2D, field_30) == 0x30);
static_assert(offsetof(tCubic2D, field_34) == 0x34);
static_assert(offsetof(tCubic2D, field_38) == 0x38);
static_assert(offsetof(tCubic2D, field_3c) == 0x3c);
static_assert(offsetof(tCubic2D, field_40) == 0x40);
static_assert(offsetof(tCubic2D, field_44) == 0x44);
static_assert(offsetof(tCubic2D, field_48) == 0x48);
static_assert(offsetof(tCubic2D, field_4c) == 0x4c);
static_assert(offsetof(tCubic2D, field_50) == 0x50);
static_assert(offsetof(tCubic2D, field_54) == 0x54);
static_assert(offsetof(tCubic2D, field_56) == 0x56);

}  // namespace nfs::frontend
