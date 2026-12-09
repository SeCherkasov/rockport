#pragma once

#include <cstddef>

namespace nfs::file {

// The class whose vtable is at 0x008C2088, as its methods read it: the body
// at 0x007EEB7D stores it at +0x00 (at 0x007EEBAD); its slots hold
// 0x007EEBC5. Offsets are from the bodies at 0x007EEB7D, 0x007EEBC5; the
// size is not known (no allocation site read).
struct Class_008C2088 {
    unsigned field_0;
    unsigned char pad_4[0xd];
    unsigned char field_11;
    unsigned char pad_12[0x12];
    unsigned field_24;
    unsigned char pad_28[0x4];
    unsigned field_2c;
};

static_assert(offsetof(Class_008C2088, field_0) == 0x0);
static_assert(offsetof(Class_008C2088, field_11) == 0x11);
static_assert(offsetof(Class_008C2088, field_24) == 0x24);
static_assert(offsetof(Class_008C2088, field_2c) == 0x2c);

}  // namespace nfs::file
