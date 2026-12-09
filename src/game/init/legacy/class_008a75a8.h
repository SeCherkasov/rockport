#pragma once

#include <cstddef>

namespace nfs::init {

// The class whose vtable is at 0x008A75A8.
// It is written at +0 by 0x0063B120 (at 0x0063B143).
// Offsets are from the body at 0x0063B120;
// the size is not known.
struct Class_008A75A8 {
    unsigned field_0;
    unsigned char pad_4[0x4];
    unsigned field_8;
    unsigned char pad_c[0xc];
    unsigned field_18;
    unsigned field_1c;
    unsigned field_20;
    unsigned field_24;
    unsigned field_28;
    unsigned field_2c;
};

static_assert(offsetof(Class_008A75A8, field_0) == 0x0);
static_assert(offsetof(Class_008A75A8, field_8) == 0x8);
static_assert(offsetof(Class_008A75A8, field_18) == 0x18);
static_assert(offsetof(Class_008A75A8, field_1c) == 0x1c);
static_assert(offsetof(Class_008A75A8, field_20) == 0x20);
static_assert(offsetof(Class_008A75A8, field_24) == 0x24);
static_assert(offsetof(Class_008A75A8, field_28) == 0x28);
static_assert(offsetof(Class_008A75A8, field_2c) == 0x2c);

}  // namespace nfs::init
