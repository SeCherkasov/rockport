#pragma once

#include <cstddef>

namespace nfs::dead {

// The class whose vtable is at 0x008953FC, as its methods read it: the body
// at 0x004873B0 stores it at +0x00 (at 0x004873B6). Offsets are from the
// bodies at 0x004873B0; the size is not known (no allocation site read).
struct Class_008953FC {
    unsigned field_0;
    unsigned field_4;
    unsigned field_8;
    unsigned field_c;
    unsigned field_10;
    unsigned char field_14;
};

static_assert(offsetof(Class_008953FC, field_0) == 0x0);
static_assert(offsetof(Class_008953FC, field_4) == 0x4);
static_assert(offsetof(Class_008953FC, field_8) == 0x8);
static_assert(offsetof(Class_008953FC, field_c) == 0xc);
static_assert(offsetof(Class_008953FC, field_10) == 0x10);
static_assert(offsetof(Class_008953FC, field_14) == 0x14);

}  // namespace nfs::dead
