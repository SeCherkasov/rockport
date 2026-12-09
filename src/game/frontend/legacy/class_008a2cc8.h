#pragma once

#include <cstddef>

namespace nfs::frontend {

// The class whose vtable is at 0x008A2CC8, as its methods read it. Offsets
// are from the body at 0x005B18D0; the size is not known (no constructor
// read).
struct Class_008A2CC8 {
    unsigned char pad_0[0x4];
    int* field_4;
    int* field_8;
    unsigned char* field_c;
};
static_assert(offsetof(Class_008A2CC8, field_4) == 0x4);
static_assert(offsetof(Class_008A2CC8, field_8) == 0x8);
static_assert(offsetof(Class_008A2CC8, field_c) == 0xc);

}  // namespace nfs::frontend
