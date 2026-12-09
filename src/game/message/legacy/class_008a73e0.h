#pragma once

#include <cstddef>

namespace nfs::message {

// The class whose vtable is at 0x008A73E0, as its methods read it. The
// table is tied to the class: the constructor 0x00643E60 stores it (at
// 0x00643E80). The other bodies get `this` passed on from those; each link
// is checked against the original. Offsets are from the bodies at
// 0x00624C20, 0x00643E60; the size is not known (no allocation read). The
// words at +0x8, +0xC, +0x14 are read with different types and stay At<> in
// the bodies.
struct Class_008A73E0 {
    unsigned field_0;
    unsigned field_4;
    unsigned char pad_8[0x8];
    unsigned field_10;
    unsigned char pad_14[0x4];
    unsigned field_18;
};
static_assert(offsetof(Class_008A73E0, field_0) == 0x0);
static_assert(offsetof(Class_008A73E0, field_4) == 0x4);
static_assert(offsetof(Class_008A73E0, field_10) == 0x10);
static_assert(offsetof(Class_008A73E0, field_18) == 0x18);

}  // namespace nfs::message
