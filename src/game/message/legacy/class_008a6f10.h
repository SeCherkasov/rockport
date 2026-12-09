#pragma once

#include <cstddef>

namespace nfs::message {

// The class whose vtable is at 0x008A6F10, as its methods read it: the body
// at 0x00622C20 stores it at +0x00 (at 0x00622C4E). Offsets are from the
// bodies at 0x00622C20; the size is not known (no allocation site read).
struct Class_008A6F10 {
    unsigned field_0;
    unsigned field_4;
    unsigned field_8;
    unsigned field_c;
    unsigned field_10;
    unsigned field_14;
    unsigned field_18;
};

static_assert(offsetof(Class_008A6F10, field_0) == 0x0);
static_assert(offsetof(Class_008A6F10, field_4) == 0x4);
static_assert(offsetof(Class_008A6F10, field_8) == 0x8);
static_assert(offsetof(Class_008A6F10, field_c) == 0xc);
static_assert(offsetof(Class_008A6F10, field_10) == 0x10);
static_assert(offsetof(Class_008A6F10, field_14) == 0x14);
static_assert(offsetof(Class_008A6F10, field_18) == 0x18);

}  // namespace nfs::message
