#pragma once

#include <cstddef>

namespace nfs::stl {

// The class whose vtable is at 0x008A34C4, as its methods read it. Offsets are
// from the bodies at 0x005CBCA0 (stores the table at +0x00), 0x005D5B10 (a
// slot of the table), 0x005D5B30 (called with the same this from 0x005D5B10);
// the size is not known (no allocation site read).
struct Class_008A34C4 {
    unsigned field_0;
    unsigned char field_4;
    unsigned char field_5;
    unsigned char pad_6[0x2];
    unsigned field_8;
};

static_assert(offsetof(Class_008A34C4, field_0) == 0x0);
static_assert(offsetof(Class_008A34C4, field_4) == 0x4);
static_assert(offsetof(Class_008A34C4, field_5) == 0x5);
static_assert(offsetof(Class_008A34C4, field_8) == 0x8);

}  // namespace nfs::stl
