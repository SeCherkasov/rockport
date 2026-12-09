#pragma once

#include <cstddef>

namespace nfs::net {

// The class whose vtable is at 0x008B5D9C.
// It is written at +0 by 0x007891B0 (at 0x007891B9).
// Offsets are from the body at 0x007891B0;
// the size is not known.
struct Class_008B5D9C {
    unsigned field_0;
    unsigned char pad_4[0x4];
    void* field_8;
    unsigned field_c;
};

static_assert(offsetof(Class_008B5D9C, field_0) == 0x0);
static_assert(offsetof(Class_008B5D9C, field_8) == 0x8);
static_assert(offsetof(Class_008B5D9C, field_c) == 0xc);

}  // namespace nfs::net
