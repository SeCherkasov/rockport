#pragma once

#include <cstddef>

namespace nfs::frontend {

// The class whose vtable is at 0x008A2C68, as its methods read it. Offsets
// are from the body at 0x005B7020; +0x04 and +0x08 are read with two types
// and stay At<> in the body. The size is not known (no constructor read).
// The field at +0x0 is from the bodies at 0x005B0420, 0x005B0440.
struct Class_008A2C68 {
    unsigned field_0;
    unsigned char pad_4[0x8];
    unsigned field_c;
    unsigned field_10;
};
static_assert(offsetof(Class_008A2C68, field_0) == 0x0);
static_assert(offsetof(Class_008A2C68, field_c) == 0xc);
static_assert(offsetof(Class_008A2C68, field_10) == 0x10);

}  // namespace nfs::frontend
