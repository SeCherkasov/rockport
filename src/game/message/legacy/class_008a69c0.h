#pragma once

#include <cstddef>

namespace nfs::message {

// The class whose vtable is at 0x008A69C0 (0x00637E70 stores it at +0x0).
// Offsets are from the body at 0x00637E70; the size is not known (no
// allocation site read).
struct Class_008A69C0 {
    unsigned field_0;
    unsigned char pad_4[0x4];
    unsigned field_8;
    unsigned field_c;
};

static_assert(offsetof(Class_008A69C0, field_0) == 0x0);
static_assert(offsetof(Class_008A69C0, field_8) == 0x8);
static_assert(offsetof(Class_008A69C0, field_c) == 0xc);

}  // namespace nfs::message
