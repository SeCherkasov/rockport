#pragma once

#include <cstddef>
#include "core/original.h"
#include "game/attrib/collections/collection_handle.h"

namespace nfs::car {
struct RacerTireConstructionArguments;
struct RacerTireFrameArguments;

// SuspensionRacer::Tire, as its methods read it. Offsets are from the bodies
// at 0x0068DFE0, 0x0068E090, 0x0069D970 and 0x0069DA90, and from the racer's
// bodies that reach the tires through +0x1B4..+0x1C0; the size is the
// operand of FastMem_Alloc in SuspensionRacer::CreateTires (0x0069E305,
// `push 0x140`). The names beside the fields are the reference's, whose
// layout matches here with no shift (+0xC4 mRadius, +0xF8 field_f8,
// +0x100/+0x104 the two spec pointers). Offsets written with two types stay
// At<> in the bodies and are not fields here.
// Fields at +0x5C, +0x60, +0x64, +0xC8, +0xCC, +0xD8, +0xDC, +0xE0, +0xE4,
// +0xEC, +0x100, +0x104, +0x10C, +0x11C, +0x120, +0x124, +0x12C, +0x13C are
// from the bodies at 0x0068DFE0, 0x0068E090, 0x0068E220 (their `this` traced
// to this class in the original: constructor, table slot or caller).
struct __attribute__((may_alias)) SuspensionRacer_Tire {
    SuspensionRacer_Tire* Construct(RacerTireConstructionArguments&);
    unsigned BeginFrame(RacerTireFrameArguments&);
    static void* NFS_THISCALL ConstructEntry(void*, float, int, unsigned, unsigned);
    static unsigned NFS_THISCALL BeginFrameEntry(void*, unsigned, unsigned, unsigned, unsigned);
    unsigned char pad_0[0x3c];
    float field_3c;
    float field_40;
    float field_44;
    float field_48;
    float field_4c;
    float field_50;
    float field_54;
    unsigned char pad_58[0x4];
    unsigned field_5c;
    unsigned field_60;
    unsigned field_64;
    float field_68;
    float field_6c;
    float field_70;
    float field_74;
    float field_78;
    unsigned char pad_7c[0x10];
    float field_8c;
    float field_90;
    float field_94;
    unsigned char pad_98[0x4];
    attrib::CollectionHandle surfaceAttributes;
    unsigned char pad_b0[0x14];
    float field_c4;
    float field_c8;
    float field_cc;
    union {
        unsigned char pad_d0[0x8];
        struct { unsigned field_d0, field_d4; };
    };
    unsigned field_d8;
    unsigned field_dc;
    unsigned field_e0;
    unsigned field_e4;
    union { unsigned char pad_e8[0x4]; unsigned field_e8; };
    unsigned field_ec;
    union {
        unsigned char pad_f0[0x8];
        struct { unsigned field_f0, field_f4; };
    };
    int field_f8;
    union { unsigned char pad_fc[0x4]; unsigned field_fc; };
    void* field_100;
    const void* field_104;
    union { unsigned char pad_108[0x4]; unsigned field_108; };
    unsigned field_10c;
    union { unsigned char pad_110[0x4]; unsigned field_110; };
    unsigned field_114;
    union { unsigned char pad_118[0x4]; unsigned field_118; };
    unsigned field_11c;
    unsigned field_120;
    unsigned field_124;
    union { unsigned char pad_128[0x4]; unsigned field_128; };
    unsigned field_12c;
    union { unsigned char pad_130[0x4]; unsigned field_130; };
    unsigned char field_134;
    unsigned char pad_135[0x3];
    unsigned field_138;
    unsigned field_13c;
private:
    void ResetConstructedState();
    void PublishConstructionDefaults();
    void PrepareFrameDirection();
};

static_assert(offsetof(SuspensionRacer_Tire, field_3c) == 0x3c);
static_assert(offsetof(SuspensionRacer_Tire, field_40) == 0x40);
static_assert(offsetof(SuspensionRacer_Tire, field_44) == 0x44);
static_assert(offsetof(SuspensionRacer_Tire, field_48) == 0x48);
static_assert(offsetof(SuspensionRacer_Tire, field_4c) == 0x4c);
static_assert(offsetof(SuspensionRacer_Tire, field_50) == 0x50);
static_assert(offsetof(SuspensionRacer_Tire, field_54) == 0x54);
static_assert(offsetof(SuspensionRacer_Tire, field_5c) == 0x5c);
static_assert(offsetof(SuspensionRacer_Tire, field_60) == 0x60);
static_assert(offsetof(SuspensionRacer_Tire, field_64) == 0x64);
static_assert(offsetof(SuspensionRacer_Tire, field_68) == 0x68);
static_assert(offsetof(SuspensionRacer_Tire, field_6c) == 0x6c);
static_assert(offsetof(SuspensionRacer_Tire, field_70) == 0x70);
static_assert(offsetof(SuspensionRacer_Tire, field_74) == 0x74);
static_assert(offsetof(SuspensionRacer_Tire, field_78) == 0x78);
static_assert(offsetof(SuspensionRacer_Tire, field_8c) == 0x8c);
static_assert(offsetof(SuspensionRacer_Tire, field_90) == 0x90);
static_assert(offsetof(SuspensionRacer_Tire, field_94) == 0x94);
static_assert(offsetof(SuspensionRacer_Tire, surfaceAttributes) == 0x9c);
static_assert(offsetof(SuspensionRacer_Tire, field_c4) == 0xc4);
static_assert(offsetof(SuspensionRacer_Tire, field_c8) == 0xc8);
static_assert(offsetof(SuspensionRacer_Tire, field_cc) == 0xcc);
static_assert(offsetof(SuspensionRacer_Tire, field_d8) == 0xd8);
static_assert(offsetof(SuspensionRacer_Tire, field_dc) == 0xdc);
static_assert(offsetof(SuspensionRacer_Tire, field_e0) == 0xe0);
static_assert(offsetof(SuspensionRacer_Tire, field_e4) == 0xe4);
static_assert(offsetof(SuspensionRacer_Tire, field_ec) == 0xec);
static_assert(offsetof(SuspensionRacer_Tire, field_f8) == 0xf8);
static_assert(offsetof(SuspensionRacer_Tire, field_100) == 0x100);
static_assert(offsetof(SuspensionRacer_Tire, field_104) == 0x104);
static_assert(offsetof(SuspensionRacer_Tire, field_10c) == 0x10c);
static_assert(offsetof(SuspensionRacer_Tire, field_114) == 0x114);
static_assert(offsetof(SuspensionRacer_Tire, field_11c) == 0x11c);
static_assert(offsetof(SuspensionRacer_Tire, field_120) == 0x120);
static_assert(offsetof(SuspensionRacer_Tire, field_124) == 0x124);
static_assert(offsetof(SuspensionRacer_Tire, field_12c) == 0x12c);
static_assert(offsetof(SuspensionRacer_Tire, field_134) == 0x134);
static_assert(offsetof(SuspensionRacer_Tire, field_138) == 0x138);
static_assert(offsetof(SuspensionRacer_Tire, field_13c) == 0x13c);
static_assert(offsetof(SuspensionRacer_Tire, field_d0) == 0xd0);
static_assert(offsetof(SuspensionRacer_Tire, field_d4) == 0xd4);
static_assert(offsetof(SuspensionRacer_Tire, field_e8) == 0xe8);
static_assert(offsetof(SuspensionRacer_Tire, field_f0) == 0xf0);
static_assert(offsetof(SuspensionRacer_Tire, field_f4) == 0xf4);
static_assert(offsetof(SuspensionRacer_Tire, field_fc) == 0xfc);
static_assert(offsetof(SuspensionRacer_Tire, field_108) == 0x108);
static_assert(offsetof(SuspensionRacer_Tire, field_110) == 0x110);
static_assert(offsetof(SuspensionRacer_Tire, field_118) == 0x118);
static_assert(offsetof(SuspensionRacer_Tire, field_128) == 0x128);
static_assert(offsetof(SuspensionRacer_Tire, field_130) == 0x130);
static_assert(sizeof(SuspensionRacer_Tire) == 0x140);

}  // namespace nfs::car
