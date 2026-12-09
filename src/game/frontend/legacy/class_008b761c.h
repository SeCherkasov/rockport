#pragma once

#include <cstddef>

namespace nfs::frontend {

// The class whose vtable is at 0x008B761C (constructor 0x007AB9F0), as its
// methods read it. Offsets are from the body at 0x007ABA60; the size is not
// known (no allocation site read).
struct Class_008B761C {
    unsigned char pad_0[0x2c];
    void* field_2c;
    void* field_30;
};

static_assert(offsetof(Class_008B761C, field_2c) == 0x2c);
static_assert(offsetof(Class_008B761C, field_30) == 0x30);

}  // namespace nfs::frontend
