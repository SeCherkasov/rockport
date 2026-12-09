#pragma once

#include <cstddef>

namespace nfs::frontend {

// The class whose vtable is at 0x008A2CA8, as its methods read it. Offsets
// are from the body at 0x005B15C0; the size is not known (no constructor
// read).
struct Class_008A2CA8 {
    unsigned char pad_0[0x4];
    unsigned field_4;
    void* field_8;
};
static_assert(offsetof(Class_008A2CA8, field_4) == 0x4);
static_assert(offsetof(Class_008A2CA8, field_8) == 0x8);

}  // namespace nfs::frontend
