#pragma once

#include <cstddef>

namespace nfs::frontend {

// The class whose vtable is at 0x0089B4B0 (stored by 0x00516780), as its
// methods read it. Offsets are from the body at 0x005162C0; the size is
// not known (no allocation site read).
struct Class_0089B4B0 {
    unsigned char pad_0[0x4];
    void* field_4;
    void* field_8;
};

static_assert(offsetof(Class_0089B4B0, field_4) == 0x4);
static_assert(offsetof(Class_0089B4B0, field_8) == 0x8);

}  // namespace nfs::frontend
