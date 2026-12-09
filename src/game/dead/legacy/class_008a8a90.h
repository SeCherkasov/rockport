#pragma once

#include <cstddef>

namespace nfs::dead {

// The class whose vtable is at 0x008A8A90, as its methods read it. The
// constructor 0x0065BE10 stores the table at +0 (at 0x0065BE25). Offsets are
// from the body at 0x0065BE10 (this-flow attribution); the size is not known
// (no allocation site read).
struct Class_008A8A90 {
    using Hook = int(Class_008A8A90*, unsigned);

    unsigned field_0;
    unsigned char pad_4[0xc];
    unsigned field_10;
    unsigned char pad_14[0x14];
    unsigned field_28;
    unsigned char pad_2c[0x10];
    unsigned field_3c;
    unsigned char pad_40[0x14];
    unsigned field_54;
    unsigned char pad_58[0x10];
    unsigned field_68;
    unsigned char pad_6c[0x14];
    unsigned field_80;
    unsigned char pad_84[0x28];
    unsigned field_ac;
    unsigned char pad_b0[0x28];
    unsigned field_d8;
    unsigned char pad_dc[0x28];
    unsigned field_104;
    unsigned char pad_108[0x4];
    unsigned field_10c;
    unsigned field_110;
    unsigned field_114;
    float field_118;
    unsigned field_11c;
    unsigned field_120;
    unsigned field_124;
    unsigned field_128;
    unsigned field_12c;
    unsigned field_130;
    unsigned short field_134;
    unsigned short field_136;
    unsigned field_138;
    unsigned field_13c;
    unsigned field_140;
    float field_144;
    unsigned field_148;
    unsigned field_14c;
    unsigned field_150;
    unsigned field_154;
    unsigned field_158;
    unsigned field_15c;
    unsigned short field_160;
    unsigned short field_162;
    unsigned field_164;
    unsigned field_168;
    Hook* hook;
};
static_assert(offsetof(Class_008A8A90, field_0) == 0x0);
static_assert(offsetof(Class_008A8A90, field_10) == 0x10);
static_assert(offsetof(Class_008A8A90, field_28) == 0x28);
static_assert(offsetof(Class_008A8A90, field_3c) == 0x3c);
static_assert(offsetof(Class_008A8A90, field_54) == 0x54);
static_assert(offsetof(Class_008A8A90, field_68) == 0x68);
static_assert(offsetof(Class_008A8A90, field_80) == 0x80);
static_assert(offsetof(Class_008A8A90, field_ac) == 0xac);
static_assert(offsetof(Class_008A8A90, field_d8) == 0xd8);
static_assert(offsetof(Class_008A8A90, field_104) == 0x104);
static_assert(offsetof(Class_008A8A90, field_10c) == 0x10c);
static_assert(offsetof(Class_008A8A90, field_110) == 0x110);
static_assert(offsetof(Class_008A8A90, field_114) == 0x114);
static_assert(offsetof(Class_008A8A90, field_118) == 0x118);
static_assert(offsetof(Class_008A8A90, field_11c) == 0x11c);
static_assert(offsetof(Class_008A8A90, field_120) == 0x120);
static_assert(offsetof(Class_008A8A90, field_124) == 0x124);
static_assert(offsetof(Class_008A8A90, field_128) == 0x128);
static_assert(offsetof(Class_008A8A90, field_12c) == 0x12c);
static_assert(offsetof(Class_008A8A90, field_130) == 0x130);
static_assert(offsetof(Class_008A8A90, field_134) == 0x134);
static_assert(offsetof(Class_008A8A90, field_136) == 0x136);
static_assert(offsetof(Class_008A8A90, field_138) == 0x138);
static_assert(offsetof(Class_008A8A90, field_13c) == 0x13c);
static_assert(offsetof(Class_008A8A90, field_140) == 0x140);
static_assert(offsetof(Class_008A8A90, field_144) == 0x144);
static_assert(offsetof(Class_008A8A90, field_148) == 0x148);
static_assert(offsetof(Class_008A8A90, field_14c) == 0x14c);
static_assert(offsetof(Class_008A8A90, field_150) == 0x150);
static_assert(offsetof(Class_008A8A90, field_154) == 0x154);
static_assert(offsetof(Class_008A8A90, field_158) == 0x158);
static_assert(offsetof(Class_008A8A90, field_15c) == 0x15c);
static_assert(offsetof(Class_008A8A90, field_160) == 0x160);
static_assert(offsetof(Class_008A8A90, field_162) == 0x162);
static_assert(offsetof(Class_008A8A90, field_164) == 0x164);
static_assert(offsetof(Class_008A8A90, field_168) == 0x168);
static_assert(offsetof(Class_008A8A90, hook) == 0x16c);

}  // namespace nfs::dead
