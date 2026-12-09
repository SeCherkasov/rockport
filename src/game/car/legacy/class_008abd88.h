#pragma once

#include <cstddef>

namespace nfs::car {

// The class whose vtable is at 0x008ABD88, as its methods read it. Read from
// the original: 0x00691110 is slot 6 of the table; 0x006A0100 is slot 7 of the
// table; 0x006AE570 is slot 9 of the table; 0x006AE630 is slot 10 of the table;
// 0x006AE4B0 is slot 8 of the table; 0x006AE150 is slot 5 of the table. Offsets
// are from the bodies at 0x00691110, 0x006A0100, 0x006AE150, 0x006AE4B0,
// 0x006AE570, 0x006AE630; the size is not known.
struct Class_008ABD88 {
    unsigned char pad_0[0x44];
    void* field_44;
    unsigned char pad_48[0x4];
    void* field_4c;
    unsigned char pad_50[0x8];
    float field_58;
    unsigned char pad_5c[0x10];
    unsigned field_6c;
    unsigned char field_70;
    unsigned char field_71;
    unsigned char pad_72[0x6];
    float field_78;
    unsigned char pad_7c[0xc];
    float field_88;
    unsigned char pad_8c[0xc];
    float field_98;
    unsigned char pad_9c[0x4];
    float field_a0;
    unsigned char pad_a4[0x4];
    float field_a8;
    unsigned char pad_ac[0x4];
    float field_b0;
    unsigned char pad_b4[0x4];
    unsigned field_b8;
    unsigned field_bc;
    float field_c0;
    unsigned field_c4;
    unsigned field_c8;
    unsigned field_cc;
    unsigned char pad_d0[0x4];
    unsigned field_d4;
    unsigned field_d8;
    unsigned field_dc;
    unsigned field_e0;
    unsigned field_e4;
    unsigned char pad_e8[0x4];
    unsigned field_ec;
};
static_assert(offsetof(Class_008ABD88, field_44) == 0x44);
static_assert(offsetof(Class_008ABD88, field_4c) == 0x4c);
static_assert(offsetof(Class_008ABD88, field_58) == 0x58);
static_assert(offsetof(Class_008ABD88, field_6c) == 0x6c);
static_assert(offsetof(Class_008ABD88, field_70) == 0x70);
static_assert(offsetof(Class_008ABD88, field_71) == 0x71);
static_assert(offsetof(Class_008ABD88, field_78) == 0x78);
static_assert(offsetof(Class_008ABD88, field_88) == 0x88);
static_assert(offsetof(Class_008ABD88, field_98) == 0x98);
static_assert(offsetof(Class_008ABD88, field_a0) == 0xa0);
static_assert(offsetof(Class_008ABD88, field_a8) == 0xa8);
static_assert(offsetof(Class_008ABD88, field_b0) == 0xb0);
static_assert(offsetof(Class_008ABD88, field_b8) == 0xb8);
static_assert(offsetof(Class_008ABD88, field_bc) == 0xbc);
static_assert(offsetof(Class_008ABD88, field_c0) == 0xc0);
static_assert(offsetof(Class_008ABD88, field_c4) == 0xc4);
static_assert(offsetof(Class_008ABD88, field_c8) == 0xc8);
static_assert(offsetof(Class_008ABD88, field_cc) == 0xcc);
static_assert(offsetof(Class_008ABD88, field_d4) == 0xd4);
static_assert(offsetof(Class_008ABD88, field_d8) == 0xd8);
static_assert(offsetof(Class_008ABD88, field_dc) == 0xdc);
static_assert(offsetof(Class_008ABD88, field_e0) == 0xe0);
static_assert(offsetof(Class_008ABD88, field_e4) == 0xe4);
static_assert(offsetof(Class_008ABD88, field_ec) == 0xec);

}  // namespace nfs::car
