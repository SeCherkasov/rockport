#pragma once

#include <cstddef>

namespace nfs::audio {

// The class whose vtable is at 0x008B1D20, as its methods read it. Offsets
// are from the bodies at 0x006FF6A0, 0x006FF6C0, 0x006FF700; the size is not
// known (no constructor read).
struct Class_008B1D20 {
    unsigned char pad_0[0x10];
    const char* field_10;
    unsigned char pad_14[0x10];
    int field_24;
    unsigned char pad_28[0x14];
    const char* field_3c;
    unsigned char pad_40[0x10];
    unsigned char field_50;
};
static_assert(offsetof(Class_008B1D20, field_10) == 0x10);
static_assert(offsetof(Class_008B1D20, field_24) == 0x24);
static_assert(offsetof(Class_008B1D20, field_3c) == 0x3c);
static_assert(offsetof(Class_008B1D20, field_50) == 0x50);

}  // namespace nfs::audio
