#pragma once

#include <cstddef>

namespace nfs::car {

// The class whose vtable is at 0x008AD350, as its methods read it. The
// table is tied to the class: the constructor 0x006B9B20 stores it (at
// 0x006B9B74). The other bodies get `this` passed on from those; each link
// is checked against the original. Offsets are from the bodies at
// 0x0069C8F0, 0x006B8A00, 0x006B9B20; the size is not known (no allocation
// read).
struct Class_008AD350 {
    unsigned field_0;
    unsigned char pad_4[0x4];
    unsigned field_8;
    unsigned char pad_c[0x28];
    void* field_34;
    unsigned char pad_38[0x14];
    unsigned field_4c;
    unsigned char pad_50[0x4];
    unsigned field_54;
    unsigned field_58;
    unsigned char pad_5c[0x4];
    unsigned field_60;
    unsigned char pad_64[0x54];
    unsigned field_b8;
    void* field_bc;
    void* field_c0;
    unsigned field_c4;
    unsigned field_c8;
    unsigned field_cc;
    unsigned field_d0;
    unsigned field_d4;
};
static_assert(offsetof(Class_008AD350, field_0) == 0x0);
static_assert(offsetof(Class_008AD350, field_8) == 0x8);
static_assert(offsetof(Class_008AD350, field_34) == 0x34);
static_assert(offsetof(Class_008AD350, field_4c) == 0x4c);
static_assert(offsetof(Class_008AD350, field_54) == 0x54);
static_assert(offsetof(Class_008AD350, field_58) == 0x58);
static_assert(offsetof(Class_008AD350, field_60) == 0x60);
static_assert(offsetof(Class_008AD350, field_b8) == 0xb8);
static_assert(offsetof(Class_008AD350, field_bc) == 0xbc);
static_assert(offsetof(Class_008AD350, field_c0) == 0xc0);
static_assert(offsetof(Class_008AD350, field_c4) == 0xc4);
static_assert(offsetof(Class_008AD350, field_c8) == 0xc8);
static_assert(offsetof(Class_008AD350, field_cc) == 0xcc);
static_assert(offsetof(Class_008AD350, field_d0) == 0xd0);
static_assert(offsetof(Class_008AD350, field_d4) == 0xd4);

}  // namespace nfs::car
