#pragma once

#include <cstddef>

namespace nfs::frontend {

// The class whose vtable is at 0x008A2CE0, as its methods read it. Offsets
// are from the body at 0x005B88D0; the size is not known (no constructor
// read).
struct Class_008A2CE0 {
    unsigned char pad_0[0x4];
    void* field_4;
};
static_assert(offsetof(Class_008A2CE0, field_4) == 0x4);

}  // namespace nfs::frontend
