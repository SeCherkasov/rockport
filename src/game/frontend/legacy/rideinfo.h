#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::frontend {

// RideInfo, as its methods read it, from the object base.
// Every offset is proven by a body that reads or writes it; a word read
// under two types stays At<> in the bodies and is not a field here.
// The size is not known here.
// +0x278, +0x27C, +0x280, +0x284, +0x288, +0x28C, +0x290, +0x294, +0x298,
// +0x29C, +0x2A0, +0x2A4, +0x2A8, +0x2AC, +0x2B0, +0x2B8, +0x2BC, +0x2C0,
// +0x2C4, +0x2C8, +0x2CC, +0x2D0, +0x2D4, +0x2D8, +0x2DC, +0x2E0, +0x2E4,
// +0x2E8, +0x2EC, +0x2F0, +0x2F4, +0x2F8, +0x2FC, +0x2FE are from the
// bodies at 0x007517D0.
struct RideInfo {
    static void NFS_THISCALL Initialize(
        RideInfo* self, unsigned handle, int mode, unsigned char firstFlag,
        unsigned char secondFlag);
    static void* NFS_THISCALL PartAt(const RideInfo* self, unsigned slot);
    static void NFS_THISCALL UpdatePartsEnabled(RideInfo* self);
    static void NFS_THISCALL SetRandomPaint(RideInfo* self);
    static void NFS_THISCALL ApplyDefaultParts(RideInfo* self);
    static void NFS_THISCALL SetRandomPart(RideInfo* self, int slot,
                                           int upgrade);
    static void* NFS_THISCALL SetPart(RideInfo* self, int slot, void* part,
                                      char refresh);

    // 0x00739A7A stores the descriptor index; 0x0075C6EB reads it.
    unsigned field_0;
    unsigned char field_4;
    unsigned char field_5;
    unsigned char field_6;
    unsigned char field_7;
    unsigned char pad_8[0x4];
    unsigned field_c;
    unsigned char pad_10[0x4];
    unsigned field_14;
    unsigned field_18;
    unsigned field_1c;
    unsigned field_20;
    unsigned field_24;
    unsigned field_28;
    unsigned field_2c;
    unsigned field_30;
    unsigned field_34;
    unsigned field_38;
    unsigned field_3c;
    unsigned field_40;
    unsigned field_44;
    unsigned field_48;
    unsigned char pad_4c[0xb4];
    void* field_100;
    void* field_104;
    void* field_108;
    void* field_10c;
    void* field_110;
    void* field_114;
    unsigned char pad_118[0x50];
    void* field_168;
    void* field_16c;
    void* field_170;
    void* field_174;
    void* field_178;
    unsigned field_17c;
    unsigned char pad_180[0xf8];
    unsigned field_278;
    unsigned field_27c;
    unsigned field_280;
    unsigned field_284;
    unsigned field_288;
    unsigned field_28c;
    unsigned field_290;
    unsigned field_294;
    unsigned field_298;
    unsigned field_29c;
    unsigned field_2a0;
    unsigned field_2a4;
    unsigned field_2a8;
    unsigned field_2ac;
    unsigned field_2b0;
    unsigned char pad_2b4[0x2];
    unsigned char field_2b6;
    unsigned char pad_2b7[0x1];
    unsigned field_2b8;
    unsigned field_2bc;
    unsigned field_2c0;
    unsigned field_2c4;
    unsigned field_2c8;
    unsigned field_2cc;
    unsigned field_2d0;
    unsigned field_2d4;
    unsigned field_2d8;
    unsigned field_2dc;
    unsigned field_2e0;
    unsigned field_2e4;
    unsigned field_2e8;
    unsigned field_2ec;
    unsigned field_2f0;
    unsigned field_2f4;
    unsigned field_2f8;
    unsigned short field_2fc;
    unsigned char field_2fe;
    unsigned char pad_2ff[0x5];
    unsigned field_304;
    int field_308;
    unsigned char field_30c;
};
static_assert(offsetof(RideInfo, field_0) == 0);
static_assert(offsetof(RideInfo, field_4) == 0x4);
static_assert(offsetof(RideInfo, field_5) == 0x5);
static_assert(offsetof(RideInfo, field_6) == 0x6);
static_assert(offsetof(RideInfo, field_7) == 0x7);
static_assert(offsetof(RideInfo, field_c) == 0xc);
static_assert(offsetof(RideInfo, field_14) == 0x14);
static_assert(offsetof(RideInfo, field_18) == 0x18);
static_assert(offsetof(RideInfo, field_1c) == 0x1c);
static_assert(offsetof(RideInfo, field_20) == 0x20);
static_assert(offsetof(RideInfo, field_24) == 0x24);
static_assert(offsetof(RideInfo, field_28) == 0x28);
static_assert(offsetof(RideInfo, field_2c) == 0x2c);
static_assert(offsetof(RideInfo, field_30) == 0x30);
static_assert(offsetof(RideInfo, field_34) == 0x34);
static_assert(offsetof(RideInfo, field_38) == 0x38);
static_assert(offsetof(RideInfo, field_3c) == 0x3c);
static_assert(offsetof(RideInfo, field_40) == 0x40);
static_assert(offsetof(RideInfo, field_44) == 0x44);
static_assert(offsetof(RideInfo, field_48) == 0x48);
static_assert(offsetof(RideInfo, field_100) == 0x100);
static_assert(offsetof(RideInfo, field_104) == 0x104);
static_assert(offsetof(RideInfo, field_108) == 0x108);
static_assert(offsetof(RideInfo, field_10c) == 0x10c);
static_assert(offsetof(RideInfo, field_110) == 0x110);
static_assert(offsetof(RideInfo, field_114) == 0x114);
static_assert(offsetof(RideInfo, field_168) == 0x168);
static_assert(offsetof(RideInfo, field_16c) == 0x16c);
static_assert(offsetof(RideInfo, field_170) == 0x170);
static_assert(offsetof(RideInfo, field_174) == 0x174);
static_assert(offsetof(RideInfo, field_178) == 0x178);
static_assert(offsetof(RideInfo, field_17c) == 0x17c);
static_assert(offsetof(RideInfo, field_278) == 0x278);
static_assert(offsetof(RideInfo, field_27c) == 0x27c);
static_assert(offsetof(RideInfo, field_280) == 0x280);
static_assert(offsetof(RideInfo, field_284) == 0x284);
static_assert(offsetof(RideInfo, field_288) == 0x288);
static_assert(offsetof(RideInfo, field_28c) == 0x28c);
static_assert(offsetof(RideInfo, field_290) == 0x290);
static_assert(offsetof(RideInfo, field_294) == 0x294);
static_assert(offsetof(RideInfo, field_298) == 0x298);
static_assert(offsetof(RideInfo, field_29c) == 0x29c);
static_assert(offsetof(RideInfo, field_2a0) == 0x2a0);
static_assert(offsetof(RideInfo, field_2a4) == 0x2a4);
static_assert(offsetof(RideInfo, field_2a8) == 0x2a8);
static_assert(offsetof(RideInfo, field_2ac) == 0x2ac);
static_assert(offsetof(RideInfo, field_2b0) == 0x2b0);
static_assert(offsetof(RideInfo, field_2b6) == 0x2b6);
static_assert(offsetof(RideInfo, field_2b8) == 0x2b8);
static_assert(offsetof(RideInfo, field_2bc) == 0x2bc);
static_assert(offsetof(RideInfo, field_2c0) == 0x2c0);
static_assert(offsetof(RideInfo, field_2c4) == 0x2c4);
static_assert(offsetof(RideInfo, field_2c8) == 0x2c8);
static_assert(offsetof(RideInfo, field_2cc) == 0x2cc);
static_assert(offsetof(RideInfo, field_2d0) == 0x2d0);
static_assert(offsetof(RideInfo, field_2d4) == 0x2d4);
static_assert(offsetof(RideInfo, field_2d8) == 0x2d8);
static_assert(offsetof(RideInfo, field_2dc) == 0x2dc);
static_assert(offsetof(RideInfo, field_2e0) == 0x2e0);
static_assert(offsetof(RideInfo, field_2e4) == 0x2e4);
static_assert(offsetof(RideInfo, field_2e8) == 0x2e8);
static_assert(offsetof(RideInfo, field_2ec) == 0x2ec);
static_assert(offsetof(RideInfo, field_2f0) == 0x2f0);
static_assert(offsetof(RideInfo, field_2f4) == 0x2f4);
static_assert(offsetof(RideInfo, field_2f8) == 0x2f8);
static_assert(offsetof(RideInfo, field_2fc) == 0x2fc);
static_assert(offsetof(RideInfo, field_2fe) == 0x2fe);
static_assert(offsetof(RideInfo, field_304) == 0x304);
static_assert(offsetof(RideInfo, field_308) == 0x308);
static_assert(offsetof(RideInfo, field_30c) == 0x30c);

}  // namespace nfs::frontend
