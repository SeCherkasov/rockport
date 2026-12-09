#pragma once

#include <cstddef>

namespace nfs::nis {

// The class whose vtable is at 0x008B0D78, as its methods read it. The
// table is tied to the class: it holds 0x006EF420 and 0x006F74F0 in its
// slots. The other bodies get `this` passed on from those; each link is
// checked against the original. Offsets are from the bodies at 0x006EA490,
// 0x006EB320, 0x006EFC90, 0x006F71B0, 0x006FD180, 0x006FD200; the size is
// not known (no allocation read). The words at +0x2AC are read with
// different types and stay At<> in the bodies.
struct Class_008B0D78 {
    unsigned char pad_0[0x2b4];
    unsigned field_2b4;
    unsigned char pad_2b8[0x94];
    unsigned field_34c;
    unsigned char pad_350[0xc];
    unsigned field_35c;
    unsigned char pad_360[0x8];
    void* field_368;
};
static_assert(offsetof(Class_008B0D78, field_2b4) == 0x2b4);
static_assert(offsetof(Class_008B0D78, field_34c) == 0x34c);
static_assert(offsetof(Class_008B0D78, field_35c) == 0x35c);
static_assert(offsetof(Class_008B0D78, field_368) == 0x368);

}  // namespace nfs::nis
