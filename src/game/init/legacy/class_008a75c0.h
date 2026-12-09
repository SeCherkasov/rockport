#pragma once

#include <cstddef>

namespace nfs::init {

// The class whose vtable is at 0x008A75C0, as its methods read it. The
// table is tied to the class: the constructor 0x0063B320 stores it (at
// 0x0063B345). The other bodies get `this` passed on from those; each link
// is checked against the original. Offsets are from the bodies at
// 0x0063B320; the size is not known (no allocation read). The words at
// +0x8, +0x1C are read with different types and stay At<> in the bodies.
struct Class_008A75C0 {
    unsigned field_0;
    unsigned char pad_4[0x8];
    unsigned field_c;
    unsigned field_10;
    unsigned field_14;
    unsigned field_18;
    unsigned char pad_1c[0x4];
    unsigned field_20;
    unsigned field_24;
    unsigned field_28;
    unsigned field_2c;
    unsigned field_30;
    unsigned field_34;
    unsigned field_38;
    unsigned char pad_3c[0xc];
    unsigned field_48;
};
static_assert(offsetof(Class_008A75C0, field_0) == 0x0);
static_assert(offsetof(Class_008A75C0, field_c) == 0xc);
static_assert(offsetof(Class_008A75C0, field_10) == 0x10);
static_assert(offsetof(Class_008A75C0, field_14) == 0x14);
static_assert(offsetof(Class_008A75C0, field_18) == 0x18);
static_assert(offsetof(Class_008A75C0, field_20) == 0x20);
static_assert(offsetof(Class_008A75C0, field_24) == 0x24);
static_assert(offsetof(Class_008A75C0, field_28) == 0x28);
static_assert(offsetof(Class_008A75C0, field_2c) == 0x2c);
static_assert(offsetof(Class_008A75C0, field_30) == 0x30);
static_assert(offsetof(Class_008A75C0, field_34) == 0x34);
static_assert(offsetof(Class_008A75C0, field_38) == 0x38);
static_assert(offsetof(Class_008A75C0, field_48) == 0x48);

}  // namespace nfs::init
