#pragma once

#include <cstddef>

namespace nfs::file {

// The class whose vtable is at 0x008C2098, as its methods read it. The table
// holds the body 0x007EEC9E in slot 1. Offsets are from the body at
// 0x007EEC9E (this-flow attribution); the size is not known (no allocation
// site read).
struct Class_008C2098 {
    unsigned char pad_0[0x11];
    unsigned char field_11;
    unsigned char pad_12[0x2];
    void* field_14;
    unsigned char pad_18[0x8];
    unsigned field_20;
    unsigned field_24;
};
static_assert(offsetof(Class_008C2098, field_11) == 0x11);
static_assert(offsetof(Class_008C2098, field_14) == 0x14);
static_assert(offsetof(Class_008C2098, field_20) == 0x20);
static_assert(offsetof(Class_008C2098, field_24) == 0x24);

}  // namespace nfs::file
