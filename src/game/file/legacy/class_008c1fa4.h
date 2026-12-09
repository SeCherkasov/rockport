#pragma once

#include <cstddef>

namespace nfs::file {

// The class whose vtable is at 0x008C1FA4, as its methods read it. The
// table is stored at +0x0 by 0x007ECFCC, 0x007ED7DF, 0x007EE758,
// 0x007EE7F5, 0x007EE88A, 0x007EE8F2 and 4 more. 0x007ED4A1 is in its
// slots. 0x007EE70B passes its `this` to 0x007ED087 unchanged. 0x007EE70B
// passes its `this` to 0x007ED884 unchanged. Offsets are from the bodies at
// 0x007ED4A1, 0x007ED7DF; the size is not known (no allocation read).
struct Class_008C1FA4 {
    unsigned field_0;
    unsigned char pad_4[0xc];
    unsigned char field_10;
    unsigned char field_11;
    unsigned char field_12;
    unsigned char pad_13[0x1];
    int field_14;
    unsigned char pad_18[0x8];
    unsigned field_20;
    unsigned field_24;
    unsigned field_28;
    unsigned field_2c;
};
static_assert(offsetof(Class_008C1FA4, field_0) == 0x0);
static_assert(offsetof(Class_008C1FA4, field_10) == 0x10);
static_assert(offsetof(Class_008C1FA4, field_11) == 0x11);
static_assert(offsetof(Class_008C1FA4, field_12) == 0x12);
static_assert(offsetof(Class_008C1FA4, field_14) == 0x14);
static_assert(offsetof(Class_008C1FA4, field_20) == 0x20);
static_assert(offsetof(Class_008C1FA4, field_24) == 0x24);
static_assert(offsetof(Class_008C1FA4, field_28) == 0x28);
static_assert(offsetof(Class_008C1FA4, field_2c) == 0x2c);

}  // namespace nfs::file
