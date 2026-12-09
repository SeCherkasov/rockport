#pragma once

#include <cstddef>

namespace nfs::frontend {

// WorldMap, as its methods read it. Offsets are from the bodies at 0x0051FB60,
// 0x00530660, 0x00530C10, 0x00530DF0, 0x00530F40, 0x00531060, 0x00531350,
// 0x005487A0, 0x00548810, 0x0055B0C0, 0x0055B8C0; the size is not known
// (no constructor read). A field is declared only where every body reads
// it as one type; the rest stay At<>.
// Fields at 0x13C, 0x154, 0x158, 0x173, 0x174 are from the bodies at
// 0x00511B80, 0x00511D90, 0x0051FAC0, 0x00530A60, 0x00530DF0, 0x00530F40,
// 0x005316A0, 0x00531760, 0x00548770, 0x00548810, 0x005488B0, 0x00552DA0.
struct WorldMap {
    unsigned char pad_0[0x34];
    void* field_34;
    unsigned char pad_38[0xec];
    void* field_124;
    unsigned char pad_128[0xc];
    float field_134;
    float field_138;
    const void* field_13c;
    void* field_140;
    float field_144;
    float field_148;
    float field_14c;
    float field_150;
    void* field_154;
    unsigned char* field_158;
    unsigned char pad_15c[0x4];
    unsigned char* field_160;
    int field_164;
    int field_168;
    int field_16c;
    unsigned char field_170;
    unsigned char pad_171[0x2];
    unsigned char field_173;
    float field_174;
};
static_assert(offsetof(WorldMap, field_34) == 0x34);
static_assert(offsetof(WorldMap, field_124) == 0x124);
static_assert(offsetof(WorldMap, field_134) == 0x134);
static_assert(offsetof(WorldMap, field_138) == 0x138);
static_assert(offsetof(WorldMap, field_13c) == 0x13c);
static_assert(offsetof(WorldMap, field_140) == 0x140);
static_assert(offsetof(WorldMap, field_144) == 0x144);
static_assert(offsetof(WorldMap, field_148) == 0x148);
static_assert(offsetof(WorldMap, field_14c) == 0x14c);
static_assert(offsetof(WorldMap, field_150) == 0x150);
static_assert(offsetof(WorldMap, field_154) == 0x154);
static_assert(offsetof(WorldMap, field_158) == 0x158);
static_assert(offsetof(WorldMap, field_160) == 0x160);
static_assert(offsetof(WorldMap, field_164) == 0x164);
static_assert(offsetof(WorldMap, field_168) == 0x168);
static_assert(offsetof(WorldMap, field_16c) == 0x16c);
static_assert(offsetof(WorldMap, field_170) == 0x170);
static_assert(offsetof(WorldMap, field_173) == 0x173);
static_assert(offsetof(WorldMap, field_174) == 0x174);

}  // namespace nfs::frontend
