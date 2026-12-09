#pragma once

#include <cstddef>

namespace nfs::frontend {

// The class whose vtable is at 0x008A2C70, as its methods read it. Offsets
// are from the body at 0x005B7140; the size is not known (no constructor
// read).
struct Class_008A2C70 {
    unsigned char pad_0[0x4];
    unsigned char* field_4;
    unsigned field_8;
};
static_assert(offsetof(Class_008A2C70, field_4) == 0x4);
static_assert(offsetof(Class_008A2C70, field_8) == 0x8);

}  // namespace nfs::frontend
