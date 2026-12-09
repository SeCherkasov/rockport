#pragma once

#include <cstddef>

namespace nfs::frontend {

// The class whose vtable is at 0x008A2C7C, as its methods read it. Offsets are
// from the bodies at 0x005B06F0 (stores the table at +0x00); the size is not
// known (no allocation site read).
struct Class_008A2C7C {
    unsigned field_0;
    unsigned field_4;
    unsigned field_8;
    unsigned field_c;
    unsigned field_10;
};

static_assert(offsetof(Class_008A2C7C, field_0) == 0x0);
static_assert(offsetof(Class_008A2C7C, field_4) == 0x4);
static_assert(offsetof(Class_008A2C7C, field_8) == 0x8);
static_assert(offsetof(Class_008A2C7C, field_c) == 0xc);
static_assert(offsetof(Class_008A2C7C, field_10) == 0x10);

}  // namespace nfs::frontend
