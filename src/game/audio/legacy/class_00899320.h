#pragma once

#include <cstddef>

namespace nfs::audio {

// The class whose vtable is at 0x00899320, as its methods read it. The
// table is tied to the class: the constructor 0x004F5410 stores it (at
// 0x004F542F). The other bodies get `this` passed on from those; each link
// is checked against the original. Offsets are from the bodies at
// 0x004F5360, 0x004F5410; the size is not known (no allocation read). The
// words at +0xC, +0x24, +0x28, +0x2C, +0x30, +0x34 are read with different
// types and stay At<> in the bodies.
struct Class_00899320 {
    unsigned field_0;
    unsigned field_4;
    unsigned char field_8;
    unsigned char pad_9[0x7];
    unsigned field_10;
    unsigned field_14;
    unsigned field_18;
    unsigned short field_1c;
};
static_assert(offsetof(Class_00899320, field_0) == 0x0);
static_assert(offsetof(Class_00899320, field_4) == 0x4);
static_assert(offsetof(Class_00899320, field_8) == 0x8);
static_assert(offsetof(Class_00899320, field_10) == 0x10);
static_assert(offsetof(Class_00899320, field_14) == 0x14);
static_assert(offsetof(Class_00899320, field_18) == 0x18);
static_assert(offsetof(Class_00899320, field_1c) == 0x1c);

}  // namespace nfs::audio
