#pragma once

#include <cstddef>

namespace nfs::frontend {

// The class whose vtable is at 0x008A2CD0, as its methods read it. Offsets
// are from the body at 0x005BC670; the size is not known (no constructor
// read).
struct Class_008A2CD0 {
    unsigned char pad_0[0x8];
    unsigned char** field_8;
};
static_assert(offsetof(Class_008A2CD0, field_8) == 0x8);

}  // namespace nfs::frontend
