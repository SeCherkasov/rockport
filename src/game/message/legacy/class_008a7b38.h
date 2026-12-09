#pragma once

#include <cstddef>

namespace nfs::message {

// The class whose vtable is at 0x008A7B38, as its methods read it: the body
// at 0x00631420 stores it at +0x00 (at 0x00631458). Offsets are from the
// bodies at 0x00631420; the size is not known (no allocation site read).
struct Class_008A7B38 {
    unsigned field_0;
    unsigned field_4;
    int field_8;
};

static_assert(offsetof(Class_008A7B38, field_0) == 0x0);
static_assert(offsetof(Class_008A7B38, field_4) == 0x4);
static_assert(offsetof(Class_008A7B38, field_8) == 0x8);

}  // namespace nfs::message
