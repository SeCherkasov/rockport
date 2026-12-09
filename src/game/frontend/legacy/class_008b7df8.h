#pragma once

#include <cstddef>

namespace nfs::frontend {

// The class whose vtable is at 0x008B7DF8, as its methods read it. Offsets
// are from the bodies at 0x007AA900, 0x007B0E00, 0x007BB680, 0x007BF460,
// 0x007C1770; the size is not known (no constructor read). The words at
// +0x10, +0x38, +0x1A4 and +0x1A8 are read with different types by
// different methods of the table and stay At<> there.
// The fields at +0x0, +0x20, +0x2C, +0x30, +0x3C, +0x40, +0x44, +0x48,
// +0x4C, +0x50, +0x58, +0x5C, +0x60, +0x64, +0x74, +0x7C, +0x88, +0x8C,
// +0x90, +0x94, +0x98, +0x9C, +0xA0, +0xA4, +0xAC, +0xB0, +0xB4, +0xB8,
// +0xBC, +0xC0, +0xC4, +0xC8, +0xCC, +0xD0, +0xD4, +0xD8, +0x104, +0x108,
// +0x138, +0x158, +0x160 are from the bodies at 0x007A2F80, 0x007A77C0,
// 0x007AADE0, 0x007AB370, 0x007AD640, 0x007B9A80, 0x007BA4A0, 0x007BA520
// and others.
struct Class_008B7DF8 {
    unsigned field_0;
    unsigned char pad_4[0x1c];
    unsigned char field_20;
    unsigned char pad_21[0xb];
    int field_2c;
    void* field_30;
    void* field_34;
    unsigned char pad_38[0x4];
    void* field_3c;
    void* field_40;
    void* field_44;
    void* field_48;
    void* field_4c;
    unsigned field_50;
    unsigned char pad_54[0x3];
    unsigned char field_57;
    unsigned field_58;
    unsigned field_5c;
    unsigned field_60;
    unsigned field_64;
    unsigned field_68;
    unsigned char pad_6c[0x8];
    unsigned field_74;
    unsigned char pad_78[0x4];
    unsigned field_7c;
    unsigned char pad_80[0x8];
    unsigned field_88;
    unsigned field_8c;
    unsigned field_90;
    unsigned field_94;
    unsigned field_98;
    unsigned field_9c;
    unsigned field_a0;
    unsigned field_a4;
    unsigned char pad_a8[0x4];
    unsigned field_ac;
    unsigned field_b0;
    unsigned field_b4;
    unsigned field_b8;
    unsigned field_bc;
    unsigned field_c0;
    unsigned field_c4;
    unsigned field_c8;
    unsigned field_cc;
    unsigned field_d0;
    unsigned field_d4;
    unsigned field_d8;
    unsigned char pad_dc[0x28];
    void* field_104;
    void* field_108;
    void* field_10c;
    unsigned field_110;
    unsigned char pad_114[0x5];
    unsigned char field_119;
    unsigned char field_11a;
    unsigned char pad_11b[0x1];
    unsigned char field_11c;
    unsigned char pad_11d[0xc];
    unsigned char field_129;
    unsigned char pad_12a[0xe];
    unsigned field_138;
    unsigned char pad_13c[0xc];
    unsigned char field_148;
    unsigned char pad_149[0x3];
    unsigned field_14c;
    unsigned field_150;
    unsigned field_154;
    unsigned field_158;
    unsigned char pad_15c[0x4];
    unsigned field_160;
    unsigned char pad_164[0x41];
    unsigned char field_1a5;
    unsigned char pad_1a6[0x6];
    unsigned field_1ac;
    unsigned field_1b0;
};
static_assert(offsetof(Class_008B7DF8, field_0) == 0x0);
static_assert(offsetof(Class_008B7DF8, field_20) == 0x20);
static_assert(offsetof(Class_008B7DF8, field_2c) == 0x2c);
static_assert(offsetof(Class_008B7DF8, field_30) == 0x30);
static_assert(offsetof(Class_008B7DF8, field_34) == 0x34);
static_assert(offsetof(Class_008B7DF8, field_3c) == 0x3c);
static_assert(offsetof(Class_008B7DF8, field_40) == 0x40);
static_assert(offsetof(Class_008B7DF8, field_44) == 0x44);
static_assert(offsetof(Class_008B7DF8, field_48) == 0x48);
static_assert(offsetof(Class_008B7DF8, field_4c) == 0x4c);
static_assert(offsetof(Class_008B7DF8, field_50) == 0x50);
static_assert(offsetof(Class_008B7DF8, field_57) == 0x57);
static_assert(offsetof(Class_008B7DF8, field_58) == 0x58);
static_assert(offsetof(Class_008B7DF8, field_5c) == 0x5c);
static_assert(offsetof(Class_008B7DF8, field_60) == 0x60);
static_assert(offsetof(Class_008B7DF8, field_64) == 0x64);
static_assert(offsetof(Class_008B7DF8, field_68) == 0x68);
static_assert(offsetof(Class_008B7DF8, field_74) == 0x74);
static_assert(offsetof(Class_008B7DF8, field_7c) == 0x7c);
static_assert(offsetof(Class_008B7DF8, field_88) == 0x88);
static_assert(offsetof(Class_008B7DF8, field_8c) == 0x8c);
static_assert(offsetof(Class_008B7DF8, field_90) == 0x90);
static_assert(offsetof(Class_008B7DF8, field_94) == 0x94);
static_assert(offsetof(Class_008B7DF8, field_98) == 0x98);
static_assert(offsetof(Class_008B7DF8, field_9c) == 0x9c);
static_assert(offsetof(Class_008B7DF8, field_a0) == 0xa0);
static_assert(offsetof(Class_008B7DF8, field_a4) == 0xa4);
static_assert(offsetof(Class_008B7DF8, field_ac) == 0xac);
static_assert(offsetof(Class_008B7DF8, field_b0) == 0xb0);
static_assert(offsetof(Class_008B7DF8, field_b4) == 0xb4);
static_assert(offsetof(Class_008B7DF8, field_b8) == 0xb8);
static_assert(offsetof(Class_008B7DF8, field_bc) == 0xbc);
static_assert(offsetof(Class_008B7DF8, field_c0) == 0xc0);
static_assert(offsetof(Class_008B7DF8, field_c4) == 0xc4);
static_assert(offsetof(Class_008B7DF8, field_c8) == 0xc8);
static_assert(offsetof(Class_008B7DF8, field_cc) == 0xcc);
static_assert(offsetof(Class_008B7DF8, field_d0) == 0xd0);
static_assert(offsetof(Class_008B7DF8, field_d4) == 0xd4);
static_assert(offsetof(Class_008B7DF8, field_d8) == 0xd8);
static_assert(offsetof(Class_008B7DF8, field_104) == 0x104);
static_assert(offsetof(Class_008B7DF8, field_108) == 0x108);
static_assert(offsetof(Class_008B7DF8, field_10c) == 0x10c);
static_assert(offsetof(Class_008B7DF8, field_110) == 0x110);
static_assert(offsetof(Class_008B7DF8, field_119) == 0x119);
static_assert(offsetof(Class_008B7DF8, field_11a) == 0x11a);
static_assert(offsetof(Class_008B7DF8, field_11c) == 0x11c);
static_assert(offsetof(Class_008B7DF8, field_129) == 0x129);
static_assert(offsetof(Class_008B7DF8, field_138) == 0x138);
static_assert(offsetof(Class_008B7DF8, field_148) == 0x148);
static_assert(offsetof(Class_008B7DF8, field_14c) == 0x14c);
static_assert(offsetof(Class_008B7DF8, field_150) == 0x150);
static_assert(offsetof(Class_008B7DF8, field_154) == 0x154);
static_assert(offsetof(Class_008B7DF8, field_158) == 0x158);
static_assert(offsetof(Class_008B7DF8, field_160) == 0x160);
static_assert(offsetof(Class_008B7DF8, field_1a5) == 0x1a5);
static_assert(offsetof(Class_008B7DF8, field_1ac) == 0x1ac);
static_assert(offsetof(Class_008B7DF8, field_1b0) == 0x1b0);

}  // namespace nfs::frontend
