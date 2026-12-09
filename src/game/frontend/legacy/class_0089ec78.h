#pragma once

#include <cstddef>

namespace nfs::frontend {

// The class whose vtable is at 0x0089EC78, as its methods read it: the body
// at 0x005558F0 stores it at +0x00 (at 0x00555912); the body at 0x0055CA20
// stores it at +0x00 (at 0x0055CA5C); its slots hold 0x0055D360. Offsets are
// from the bodies at 0x0050D9F0, 0x00537F60, 0x00539810, 0x00539920,
// 0x005558F0, 0x00555A90, 0x00555C50, 0x00556150, 0x0055CA20, 0x0055D360;
// the size is not known (no allocation site read).
struct Class_0089EC78 {
    unsigned field_0;
    unsigned char pad_4[0x8];
    unsigned char field_c;
    unsigned char pad_d[0xb];
    void* field_18;
    unsigned char pad_1c[0x14];
    unsigned char field_30;
    unsigned char pad_31[0x7];
    void* field_38;
    unsigned char pad_3c[0xc];
    unsigned field_48;
    unsigned char pad_4c[0x10];
    void* field_5c;
    unsigned char pad_60[0x78];
    unsigned field_d8;
    unsigned char field_dc;
    unsigned char pad_dd[0x7];
    void* field_e4;
    void* field_e8;
    unsigned char pad_ec[0x5c];
    void* field_148;
    void* field_14c;
    unsigned field_150;
    unsigned field_154;
    int field_158;
    unsigned field_15c;
    unsigned char field_160;
    unsigned char pad_161[0x1003];
    void* field_1164;
    unsigned char pad_1168[0x4];
    unsigned field_116c;
    unsigned field_1170;
    unsigned field_1174;
    unsigned char pad_1178[0x4];
    unsigned char field_117c;
    unsigned char field_117d;
    unsigned char pad_117e[0x2];
    int field_1180;
    unsigned char field_1184;
    unsigned char field_1185;
    unsigned char pad_1186[0x6];
    unsigned char field_118c;
    unsigned char pad_118d[0x7];
    unsigned char field_1194;
    unsigned char pad_1195[0x3];
    unsigned field_1198;
    unsigned char field_119c;
    unsigned char field_119d;
    unsigned char field_119e;
    unsigned char field_119f;
    unsigned char field_11a0;
    unsigned char field_11a1;
    unsigned char field_11a2;
    unsigned char field_11a3;
    unsigned char field_11a4;
    unsigned char field_11a5;
    unsigned char field_11a6;
    unsigned char field_11a7;
    unsigned char field_11a8;
    unsigned char pad_11a9[0x3];
    unsigned field_11ac;
    unsigned field_11b0;
    unsigned field_11b4;
    unsigned field_11b8;
    unsigned field_11bc;
};

static_assert(offsetof(Class_0089EC78, field_0) == 0x0);
static_assert(offsetof(Class_0089EC78, field_c) == 0xc);
static_assert(offsetof(Class_0089EC78, field_18) == 0x18);
static_assert(offsetof(Class_0089EC78, field_30) == 0x30);
static_assert(offsetof(Class_0089EC78, field_38) == 0x38);
static_assert(offsetof(Class_0089EC78, field_48) == 0x48);
static_assert(offsetof(Class_0089EC78, field_5c) == 0x5c);
static_assert(offsetof(Class_0089EC78, field_d8) == 0xd8);
static_assert(offsetof(Class_0089EC78, field_dc) == 0xdc);
static_assert(offsetof(Class_0089EC78, field_e4) == 0xe4);
static_assert(offsetof(Class_0089EC78, field_e8) == 0xe8);
static_assert(offsetof(Class_0089EC78, field_148) == 0x148);
static_assert(offsetof(Class_0089EC78, field_14c) == 0x14c);
static_assert(offsetof(Class_0089EC78, field_150) == 0x150);
static_assert(offsetof(Class_0089EC78, field_154) == 0x154);
static_assert(offsetof(Class_0089EC78, field_158) == 0x158);
static_assert(offsetof(Class_0089EC78, field_15c) == 0x15c);
static_assert(offsetof(Class_0089EC78, field_160) == 0x160);
static_assert(offsetof(Class_0089EC78, field_1164) == 0x1164);
static_assert(offsetof(Class_0089EC78, field_116c) == 0x116c);
static_assert(offsetof(Class_0089EC78, field_1170) == 0x1170);
static_assert(offsetof(Class_0089EC78, field_1174) == 0x1174);
static_assert(offsetof(Class_0089EC78, field_117c) == 0x117c);
static_assert(offsetof(Class_0089EC78, field_117d) == 0x117d);
static_assert(offsetof(Class_0089EC78, field_1180) == 0x1180);
static_assert(offsetof(Class_0089EC78, field_1184) == 0x1184);
static_assert(offsetof(Class_0089EC78, field_1185) == 0x1185);
static_assert(offsetof(Class_0089EC78, field_118c) == 0x118c);
static_assert(offsetof(Class_0089EC78, field_1194) == 0x1194);
static_assert(offsetof(Class_0089EC78, field_1198) == 0x1198);
static_assert(offsetof(Class_0089EC78, field_119c) == 0x119c);
static_assert(offsetof(Class_0089EC78, field_119d) == 0x119d);
static_assert(offsetof(Class_0089EC78, field_119e) == 0x119e);
static_assert(offsetof(Class_0089EC78, field_119f) == 0x119f);
static_assert(offsetof(Class_0089EC78, field_11a0) == 0x11a0);
static_assert(offsetof(Class_0089EC78, field_11a1) == 0x11a1);
static_assert(offsetof(Class_0089EC78, field_11a2) == 0x11a2);
static_assert(offsetof(Class_0089EC78, field_11a3) == 0x11a3);
static_assert(offsetof(Class_0089EC78, field_11a4) == 0x11a4);
static_assert(offsetof(Class_0089EC78, field_11a5) == 0x11a5);
static_assert(offsetof(Class_0089EC78, field_11a6) == 0x11a6);
static_assert(offsetof(Class_0089EC78, field_11a7) == 0x11a7);
static_assert(offsetof(Class_0089EC78, field_11a8) == 0x11a8);
static_assert(offsetof(Class_0089EC78, field_11ac) == 0x11ac);
static_assert(offsetof(Class_0089EC78, field_11b0) == 0x11b0);
static_assert(offsetof(Class_0089EC78, field_11b4) == 0x11b4);
static_assert(offsetof(Class_0089EC78, field_11b8) == 0x11b8);
static_assert(offsetof(Class_0089EC78, field_11bc) == 0x11bc);

}  // namespace nfs::frontend
