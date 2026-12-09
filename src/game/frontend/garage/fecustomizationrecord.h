#pragma once

#include <cstddef>
#include <cstdint>
#include "core/original.h"

namespace nfs::frontend {

// FECustomizationRecord, as its methods read it. Offsets are from the bodies
// at 0x0056F340; the size is not known (no constructor read).
struct __attribute__((may_alias)) FECustomizationRecord {
    static unsigned NFS_THISCALL __attribute__((naked, noipa))
    ResolveIdTable(FECustomizationRecord* self, void* record);

    // 0x0056F2C0 reads 139 signed WORD part indices; 0x0056F2F0 and
    // 0x00581C20 write the same prefix. The existing unsigned field_114
    // is the final WORD's alternate view, so its users retain their width.
    union {
        std::int16_t field_0[139];
        struct {
            unsigned char pad_0[0x114];
            unsigned short field_114;
        };
    };
    unsigned char pad_116[0x2];
    unsigned field_118;
    unsigned field_11c;
    unsigned field_120;
    unsigned field_124;
    unsigned field_128;
    unsigned field_12c;
    unsigned field_130;
    unsigned field_134;
    unsigned field_138;
    unsigned field_13c;
    unsigned field_140;
    unsigned field_144;
    unsigned field_148;
    unsigned field_14c;
    unsigned field_150;
    unsigned field_154;
    unsigned field_158;
    unsigned field_15c;
    unsigned field_160;
    unsigned field_164;
    unsigned field_168;
    unsigned field_16c;
    unsigned field_170;
    unsigned field_174;
    unsigned field_178;
    unsigned field_17c;
    unsigned field_180;
    unsigned field_184;
    unsigned field_188;
    unsigned field_18c;
    unsigned field_190;
};

static_assert(offsetof(FECustomizationRecord, field_0) == 0x0);
static_assert(sizeof(FECustomizationRecord::field_0) == 0x116);
static_assert(offsetof(FECustomizationRecord, field_114) == 0x114);
static_assert(offsetof(FECustomizationRecord, field_118) == 0x118);
static_assert(offsetof(FECustomizationRecord, field_11c) == 0x11c);
static_assert(offsetof(FECustomizationRecord, field_120) == 0x120);
static_assert(offsetof(FECustomizationRecord, field_124) == 0x124);
static_assert(offsetof(FECustomizationRecord, field_128) == 0x128);
static_assert(offsetof(FECustomizationRecord, field_12c) == 0x12c);
static_assert(offsetof(FECustomizationRecord, field_130) == 0x130);
static_assert(offsetof(FECustomizationRecord, field_134) == 0x134);
static_assert(offsetof(FECustomizationRecord, field_138) == 0x138);
static_assert(offsetof(FECustomizationRecord, field_13c) == 0x13c);
static_assert(offsetof(FECustomizationRecord, field_140) == 0x140);
static_assert(offsetof(FECustomizationRecord, field_144) == 0x144);
static_assert(offsetof(FECustomizationRecord, field_148) == 0x148);
static_assert(offsetof(FECustomizationRecord, field_14c) == 0x14c);
static_assert(offsetof(FECustomizationRecord, field_150) == 0x150);
static_assert(offsetof(FECustomizationRecord, field_154) == 0x154);
static_assert(offsetof(FECustomizationRecord, field_158) == 0x158);
static_assert(offsetof(FECustomizationRecord, field_15c) == 0x15c);
static_assert(offsetof(FECustomizationRecord, field_160) == 0x160);
static_assert(offsetof(FECustomizationRecord, field_164) == 0x164);
static_assert(offsetof(FECustomizationRecord, field_168) == 0x168);
static_assert(offsetof(FECustomizationRecord, field_16c) == 0x16c);
static_assert(offsetof(FECustomizationRecord, field_170) == 0x170);
static_assert(offsetof(FECustomizationRecord, field_174) == 0x174);
static_assert(offsetof(FECustomizationRecord, field_178) == 0x178);
static_assert(offsetof(FECustomizationRecord, field_17c) == 0x17c);
static_assert(offsetof(FECustomizationRecord, field_180) == 0x180);
static_assert(offsetof(FECustomizationRecord, field_184) == 0x184);
static_assert(offsetof(FECustomizationRecord, field_188) == 0x188);
static_assert(offsetof(FECustomizationRecord, field_18c) == 0x18c);
static_assert(offsetof(FECustomizationRecord, field_190) == 0x190);

}  // namespace nfs::frontend
