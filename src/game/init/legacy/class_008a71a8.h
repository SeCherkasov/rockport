#pragma once

#include <cstddef>

namespace nfs::init {

// The class whose vtable is at 0x008A71A8, as its methods read it: the body
// at 0x00623C40 stores it at +0x00 (at 0x00623C58); the body at 0x0063AA10
// stores it at +0x00 (at 0x0063AA35). Offsets are from the bodies at
// 0x00623C40, 0x0063AA10; the size is not known (no allocation site read).
struct Class_008A71A8 {
    unsigned field_0;
    unsigned field_4;
    unsigned char pad_8[0x4];
    unsigned field_c;
    unsigned field_10;
    unsigned field_14;
    unsigned field_18;
    unsigned field_1c;
    unsigned field_20;
    unsigned field_24;
    unsigned field_28;
    unsigned field_2c;
    unsigned field_30;
};

static_assert(offsetof(Class_008A71A8, field_0) == 0x0);
static_assert(offsetof(Class_008A71A8, field_4) == 0x4);
static_assert(offsetof(Class_008A71A8, field_c) == 0xc);
static_assert(offsetof(Class_008A71A8, field_10) == 0x10);
static_assert(offsetof(Class_008A71A8, field_14) == 0x14);
static_assert(offsetof(Class_008A71A8, field_18) == 0x18);
static_assert(offsetof(Class_008A71A8, field_1c) == 0x1c);
static_assert(offsetof(Class_008A71A8, field_20) == 0x20);
static_assert(offsetof(Class_008A71A8, field_24) == 0x24);
static_assert(offsetof(Class_008A71A8, field_28) == 0x28);
static_assert(offsetof(Class_008A71A8, field_2c) == 0x2c);
static_assert(offsetof(Class_008A71A8, field_30) == 0x30);

}  // namespace nfs::init
