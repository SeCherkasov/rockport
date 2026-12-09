#pragma once

#include <cstddef>

namespace nfs::attrib {

// The class whose vtable is at 0x00898D04, as its methods read it. The
// table is tied to the class: it holds 0x004EBC10 in its slots. The other
// bodies get `this` passed on from those; each link is checked against the
// original. Offsets are from the bodies at 0x004E5BB0, 0x004E5C00; the size
// is not known (no allocation read). The words at +0x10 are read with
// different types and stay At<> in the bodies.
struct Class_00898D04 {
    unsigned field_0;
    unsigned field_4;
    unsigned field_8;
    unsigned field_c;
    unsigned char pad_10[0x4];
    unsigned field_14;
    unsigned char field_18;
    unsigned char pad_19[0x3];
    unsigned field_1c;
    unsigned field_20;
};
static_assert(offsetof(Class_00898D04, field_0) == 0x0);
static_assert(offsetof(Class_00898D04, field_4) == 0x4);
static_assert(offsetof(Class_00898D04, field_8) == 0x8);
static_assert(offsetof(Class_00898D04, field_c) == 0xc);
static_assert(offsetof(Class_00898D04, field_14) == 0x14);
static_assert(offsetof(Class_00898D04, field_18) == 0x18);
static_assert(offsetof(Class_00898D04, field_1c) == 0x1c);
static_assert(offsetof(Class_00898D04, field_20) == 0x20);

}  // namespace nfs::attrib
