#pragma once

#include <cstddef>

namespace nfs::render {

// ePoly, as its methods read it. Offsets are from the bodies at 0x006C0A30;
// the size is not known.
struct ePoly {
    unsigned field_0;
    unsigned field_4;
    unsigned field_8;
    unsigned char pad_c[0x4];
    unsigned field_10;
    unsigned field_14;
    unsigned field_18;
    unsigned char pad_1c[0x4];
    unsigned field_20;
    unsigned field_24;
    unsigned field_28;
    unsigned char pad_2c[0x4];
    unsigned field_30;
    unsigned field_34;
    unsigned field_38;
    unsigned char pad_3c[0x4];
    unsigned field_40;
    unsigned field_44;
    unsigned field_48;
    unsigned field_4c;
    unsigned field_50;
    unsigned field_54;
    unsigned field_58;
    unsigned field_5c;
    unsigned char pad_60[0x20];
    unsigned field_80;
    unsigned field_84;
    unsigned field_88;
    unsigned field_8c;
    unsigned char field_90;
};
static_assert(offsetof(ePoly, field_0) == 0x0);
static_assert(offsetof(ePoly, field_4) == 0x4);
static_assert(offsetof(ePoly, field_8) == 0x8);
static_assert(offsetof(ePoly, field_10) == 0x10);
static_assert(offsetof(ePoly, field_14) == 0x14);
static_assert(offsetof(ePoly, field_18) == 0x18);
static_assert(offsetof(ePoly, field_20) == 0x20);
static_assert(offsetof(ePoly, field_24) == 0x24);
static_assert(offsetof(ePoly, field_28) == 0x28);
static_assert(offsetof(ePoly, field_30) == 0x30);
static_assert(offsetof(ePoly, field_34) == 0x34);
static_assert(offsetof(ePoly, field_38) == 0x38);
static_assert(offsetof(ePoly, field_40) == 0x40);
static_assert(offsetof(ePoly, field_44) == 0x44);
static_assert(offsetof(ePoly, field_48) == 0x48);
static_assert(offsetof(ePoly, field_4c) == 0x4c);
static_assert(offsetof(ePoly, field_50) == 0x50);
static_assert(offsetof(ePoly, field_54) == 0x54);
static_assert(offsetof(ePoly, field_58) == 0x58);
static_assert(offsetof(ePoly, field_5c) == 0x5c);
static_assert(offsetof(ePoly, field_80) == 0x80);
static_assert(offsetof(ePoly, field_84) == 0x84);
static_assert(offsetof(ePoly, field_88) == 0x88);
static_assert(offsetof(ePoly, field_8c) == 0x8c);
static_assert(offsetof(ePoly, field_90) == 0x90);

}  // namespace nfs::render
