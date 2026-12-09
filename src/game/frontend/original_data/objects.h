// The objects of the copy of the original's data owned by `frontend`, by
// name: one `extern` declaration per label, of the type its definition has
// in bss.cpp, data.cpp, rdata.cpp, in `nfs::copy`. Code names an object
// here instead of its address in the original: `::nfs::copy::data_008EB1A8`
// for the whole object read with its own type, `NFS_AT(data_008EB290, 0x14)`
// for its address plus an offset (core/original.h). The definitions include
// this header, so a declaration that drifts from its definition does not
// compile. Written by scratchpad/item3/gen_copy.py.
#pragma once

#include "core/original_data/copy.h"
#include "game/render/textures/textureinfoplatinterface.h"

namespace nfs::copy {
struct __attribute__((packed)) Bss_00919DC8 {
    uint8_t unk_00;
    uint8_t unk_01[55];
};
struct __attribute__((packed)) Bss_00919E00 {
    uint32_t unk_00;
    uint8_t unk_04[28];
};
struct __attribute__((packed)) Bss_0091A058 {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_0091C1AC {
    NfsPtr field_00;
    uint32_t unk_04[31];
};
struct __attribute__((packed)) Bss_0091C22C {
    uint32_t unk_00;
    uint8_t unk_04[28];
};
struct __attribute__((packed)) Bss_0091C24C {
    uint8_t unk_00;
    uint8_t unk_01[35];
};
struct __attribute__((packed)) Bss_0091C270 {
    char text[64];
};
struct __attribute__((packed)) Bss_0091C2B0 {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
union __attribute__((packed)) Bss_0091C2B8 {
    struct __attribute__((packed)) {
        uint32_t unk_00;
        uint8_t unk_04[60];
    };
    struct __attribute__((packed)) {
        uint16_t wide_prefix[16];
        uint8_t unk_20[32];
    };
};
struct __attribute__((packed)) Bss_0091C2F8 {
    NfsPtr field_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_0091C300 {
    uint16_t text[32];
};
struct __attribute__((packed)) Bss_0091C348 {
    uint32_t unk_00;
    uint8_t unk_04[12];
};
struct __attribute__((packed)) Bss_0091C360 {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_0091C374 {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_0091C37C {
    uint32_t unk_00;
    uint8_t unk_04[8];
};
struct __attribute__((packed)) Bss_0091C388 {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_0091C390 {
    uint32_t field_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_0091C9C0 {
    uint16_t text[32];
};
struct __attribute__((packed)) Bss_0091CA00 {
    uint16_t text[16];
};
struct __attribute__((packed)) Bss_0091CA28 {
    uint8_t field_00;
    uint8_t unk_01[3];
};
static_assert(offsetof(Bss_0091CA28, field_00) == 0);
static_assert(sizeof(Bss_0091CA28) == 4);
struct __attribute__((packed)) Bss_0091CA35 {
    uint8_t field_00;
    uint8_t unk_01[2];
};
static_assert(offsetof(Bss_0091CA35, field_00) == 0);
static_assert(sizeof(Bss_0091CA35) == 3);
struct __attribute__((packed)) Group_0091CA34 {
    uint8_t bss_0091CA34;
    Bss_0091CA35 bss_0091CA35;
};
static_assert(offsetof(Group_0091CA34, bss_0091CA35) == 1);
static_assert(sizeof(Group_0091CA34) == 4);
struct __attribute__((packed)) Bss_0091CA65 {
    uint8_t field_00;
    uint8_t unk_01[2];
};
struct __attribute__((packed)) Group_0091CA64 {
    uint8_t bss_0091CA64;
    Bss_0091CA65 bss_0091CA65;
};
struct __attribute__((packed)) Group_0091CA6C {
    uint8_t bss_0091CA6C;
    uint8_t bss_0091CA6D;
    uint8_t bss_0091CA6E;
    uint8_t bss_0091CA6F;
};
struct __attribute__((packed)) Bss_0091CA71 {
    uint8_t unk_00;
    uint8_t unk_01[2];
};
struct __attribute__((packed)) Group_0091CA70 {
    uint8_t bss_0091CA70;
    Bss_0091CA71 bss_0091CA71;
};
struct __attribute__((packed)) Bss_0091CA7C {
    uint8_t unk_00;
    uint8_t unk_01[3];
};
struct __attribute__((packed)) Group_0091CA84 {
    uint8_t bss_0091CA84;
    uint8_t bss_0091CA85;
    uint8_t bss_0091CA86;
    uint8_t bss_0091CA87;
};
struct __attribute__((packed)) Bss_0091CA88 {
    uint8_t field_00;
    uint8_t unk_01[3];
};
static_assert(offsetof(Bss_0091CA88, field_00) == 0);
static_assert(sizeof(Bss_0091CA88) == 4);
union __attribute__((packed)) Bss_0091CA9C {
    uint32_t value;
    char prefix;
};
struct __attribute__((packed)) Bss_0091CAAC {
    char text[32];
};
using Bss_0091CAE8 = uint32_t[8];
struct __attribute__((packed)) Bss_0091CB0C {
    uint8_t unk_00;
    uint8_t unk_01[3];
};
// 0x005172F2 writes vtable 0x0089B5E8; the published allocator
// is dereferenced as a vtable by 0x007E94B6/0x007E94B9.
struct __attribute__((packed)) Bss_0091CBA4 {
    NfsPtr field_00;
    uint32_t unk_04;
};
struct __attribute__((packed)) Bss_0091CBE0 {
    uint32_t field_00_bits;
    uint32_t field_04_bits;
    uint32_t field_08_bits;
    uint32_t field_0C_bits;
    uint32_t field_10_bits;
    uint32_t field_14_bits;
    uint8_t field_18;
    uint8_t unk_19;
    uint8_t unk_1A[18];
    uint32_t field_2C_bits;
    uint8_t field_30;
    uint8_t unk_31[3];
};
static_assert(sizeof(Bss_0091CBE0) == 0x34);
static_assert(offsetof(Bss_0091CBE0, field_00_bits) == 0x00);
static_assert(offsetof(Bss_0091CBE0, field_04_bits) == 0x04);
static_assert(offsetof(Bss_0091CBE0, field_08_bits) == 0x08);
static_assert(offsetof(Bss_0091CBE0, field_0C_bits) == 0x0C);
static_assert(offsetof(Bss_0091CBE0, field_10_bits) == 0x10);
static_assert(offsetof(Bss_0091CBE0, field_14_bits) == 0x14);
static_assert(offsetof(Bss_0091CBE0, field_2C_bits) == 0x2C);
static_assert(offsetof(Bss_0091CBE0, field_18) == 0x18);
static_assert(offsetof(Bss_0091CBE0, field_30) == 0x30);
struct __attribute__((packed)) Bss_0091CC14 {
    uint32_t unk_00;
    uint32_t unk_04;
    uint32_t unk_08;
    uint32_t unk_0C;
};
struct __attribute__((packed)) Bss_0091CC28 {
    uint32_t unk_00;
    uint32_t unk_04;
    uint32_t unk_08;
    uint32_t unk_0C;
};
struct __attribute__((packed)) Bss_0091CC38 {
    uint32_t unk_00;
    uint32_t unk_04;
    uint32_t unk_08;
    uint32_t unk_0C;
    uint8_t unk_10[4];
};
struct __attribute__((packed)) Bss_0091CC5C {
    char text[36];
};
struct __attribute__((packed)) Bss_0091CF00 {
    uint8_t unk_00;
    uint8_t unk_01[3];
};
struct __attribute__((packed)) Bss_0091CF41 {
    uint8_t unk_00;
    uint8_t unk_01[2];
};
struct __attribute__((packed)) Group_0091CF40 {
    uint8_t bss_0091CF40;
    Bss_0091CF41 bss_0091CF41;
};
struct __attribute__((packed)) Bss_0091CF50 {
    uint8_t unk_00;
    uint8_t unk_01[3];
};
struct __attribute__((packed)) Bss_0091CF5C {
    NfsPtr field_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_0091CF88 {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_0091CFB9 {
    uint8_t unk_00;
    uint8_t unk_01[6];
};
struct __attribute__((packed)) Group_0091CFB8 {
    uint8_t bss_0091CFB8;
    Bss_0091CFB9 bss_0091CFB9;
};
static_assert(sizeof(Group_0091CFB8) == 8);
struct __attribute__((packed)) Bss_0091D220 {
    char text[0x40];
};
static_assert(offsetof(Bss_0091D220, text) == 0);
static_assert(sizeof(Bss_0091D220) == 0x40);
struct __attribute__((packed)) Bss_0091D261 {
    uint8_t unk_00;
    uint8_t unk_01[2];
};
struct __attribute__((packed)) Group_0091D260 {
    uint8_t bss_0091D260;
    Bss_0091D261 bss_0091D261;
};
struct __attribute__((packed)) Bss_0091D264 {
    uint8_t field_00;
    uint8_t unk_01[3];
};
struct __attribute__((packed)) Bss_0091D26C {
    uint32_t unk_00;
    uint8_t unk_04[8];
};
struct __attribute__((packed)) Bss_0091D3D2 {
    uint8_t unk_00;
    uint8_t unk_01[1];
};
struct __attribute__((packed)) Group_0091D3D0 {
    uint8_t bss_0091D3D0;
    uint8_t bss_0091D3D1;
    Bss_0091D3D2 bss_0091D3D2;
};
struct __attribute__((packed)) Bss_0091D484 {
    uint32_t unk_00;
    uint32_t unk_04;
    uint32_t unk_08;
    uint32_t unk_0C;
};
struct __attribute__((packed)) Bss_0091D4A8 {
    int32_t field_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_0091D8D8 {
    uint32_t unk_00;
    uint32_t unk_04;
    uint32_t unk_08;
    uint32_t unk_0C;
};
struct __attribute__((packed)) Bss_0091D8EC {
    uint32_t unk_00;
    uint32_t unk_04;
    uint32_t unk_08;
    uint32_t unk_0C;
};
struct __attribute__((packed)) Bss_0091D904 {
    NfsPtr field_00;
    uint32_t unk_04;
};
struct __attribute__((packed)) Bss_0091D914 {
    uint32_t unk_00;
    uint32_t unk_04;
    uint32_t unk_08;
    uint32_t unk_0C;
};
struct __attribute__((packed)) Bss_0091DD0C {
    uint32_t unk_00;
    uint32_t field_04;
    uint32_t unk_08;
    uint32_t unk_0C;
};
struct __attribute__((packed)) Bss_0091DD1C {
    uint32_t unk_00;
    uint32_t field_04;
    uint32_t unk_08;
    uint32_t unk_0C;
};
struct __attribute__((packed)) Bss_0091DD2C {
    uint32_t unk_00;
    uint32_t field_04;
    uint32_t unk_08;
    uint32_t unk_0C;
};
struct __attribute__((packed)) Bss_0091DD3C {
    uint32_t unk_00;
    uint32_t field_04;
    uint32_t unk_08;
    uint32_t unk_0C;
    uint8_t unk_10[4];
};
struct __attribute__((packed)) Bss_0092609C {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_009260B8 {
    uint8_t unk_00;
    uint8_t unk_01[7];
};
struct __attribute__((packed)) Bss_0092612C {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_0093DC00 {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_0093DD0C {
    uint8_t unk_00;
    uint8_t unk_01[259];
};
struct __attribute__((packed)) Bss_00982974 {
    char field_00;
    uint8_t unk_01[3];
    uint8_t unk_04[16];
};
struct __attribute__((packed)) Bss_00982988 {
    uint8_t unk_00;
    uint8_t unk_01[3];
};
// 553DC6 -> 56E4A0: CopyN reads at most 21 source bytes; later ToUpper is not bounded here.
// The last byte overlaps the next physical label. This is a read view,
// not a NUL guarantee or a capacity bound on either original object.
struct __attribute__((packed)) Group_00982974_00 {
    Bss_00982974 bss_00982974;
    Bss_00982988 bss_00982988;
};
struct __attribute__((packed)) Group_00982974 {
    union {
        Group_00982974_00 physical;
        char text_prefix[21];
    };
};
static_assert(sizeof(Bss_00982974) == 20);
static_assert(sizeof(Bss_00982988) == 4);
static_assert(offsetof(Group_00982974, physical.bss_00982974) == 0);
static_assert(offsetof(Group_00982974, physical.bss_00982988) == 20);
static_assert(offsetof(Group_00982974, text_prefix) == 0);
static_assert(sizeof(Group_00982974) == 24);
struct __attribute__((packed)) Bss_00982C31 {
    uint8_t unk_00;
    uint8_t unk_01[2];
};
struct __attribute__((packed)) Group_00982C30 {
    uint8_t bss_00982C30;
    Bss_00982C31 bss_00982C31;
};
struct __attribute__((packed)) Bss_00982C48 {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_00982C51 {
    uint8_t unk_00;
    uint8_t unk_01[6];
};
struct __attribute__((packed)) Group_00982C50 {
    uint8_t bss_00982C50;
    Bss_00982C51 bss_00982C51;
};
struct __attribute__((packed)) Bss_009B0A84 {
    uint32_t unk_00;
    uint8_t unk_04[24];
};
struct __attribute__((packed)) Bss_009B4C08_110 {
    uint32_t field_00_bits;
    uint32_t unk_04;
    uint32_t unk_08;
    uint32_t unk_0C;
    uint32_t unk_10;
    uint32_t unk_14;
    uint8_t unk_18;
    uint32_t unk_19;
    uint32_t unk_1D;
    uint32_t unk_21;
    uint32_t unk_25;
    uint8_t unk_29;
    uint32_t unk_2A;
    uint32_t unk_2E;
    uint32_t unk_32;
    uint32_t unk_36;
    uint8_t unk_3A;
    uint32_t unk_3B;
    uint32_t unk_3F;
    uint32_t unk_43;
    uint32_t unk_47;
    uint8_t unk_4B;
    uint32_t unk_4C;
    uint32_t unk_50;
    uint32_t unk_54;
    uint32_t unk_58;
    uint8_t unk_5C;
    uint32_t unk_5D;
    uint32_t unk_61;
    uint32_t unk_65;
    uint32_t unk_69;
    uint8_t unk_6D;
    uint32_t unk_6E;
    uint32_t unk_72;
    uint32_t unk_76;
    uint32_t unk_7A;
    uint8_t unk_7E;
    uint32_t unk_7F;
    uint32_t unk_83;
    uint32_t unk_87;
    uint32_t unk_8B;
    uint8_t unk_8F;
    uint32_t unk_90;
    uint32_t unk_94;
    uint32_t unk_98;
    uint32_t unk_9C;
    uint8_t unk_A0;
    uint32_t unk_A1;
    uint32_t unk_A5;
    uint32_t unk_A9;
    uint32_t unk_AD;
    uint8_t unk_B1;
    uint32_t unk_B2;
    uint32_t unk_B6;
    uint32_t unk_BA;
    uint32_t unk_BE;
    uint8_t unk_C2;
    uint32_t unk_C3;
    uint32_t unk_C7;
    uint32_t unk_CB;
    uint32_t unk_CF;
    uint8_t unk_D3;
    uint32_t unk_D4;
    uint32_t unk_D8;
    uint32_t unk_DC;
    uint32_t unk_E0;
    uint8_t unk_E4;
    uint32_t unk_E5;
    uint32_t unk_E9;
    uint32_t unk_ED;
    uint32_t unk_F1;
    uint8_t unk_F5;
    uint32_t unk_F6;
    uint32_t unk_FA;
    uint32_t unk_FE;
    uint32_t unk_102;
    uint8_t unk_106;
    uint32_t unk_107;
    uint32_t unk_10B;
    uint32_t unk_10F;
    uint32_t unk_113;
    uint8_t unk_117;
    uint32_t unk_118;
    uint32_t unk_11C;
    uint32_t unk_120;
    uint32_t unk_124;
    uint8_t unk_128;
    uint32_t unk_129;
    uint32_t unk_12D;
    uint32_t unk_131;
    uint32_t unk_135;
    uint8_t unk_139;
    uint32_t unk_13A;
    uint32_t unk_13E;
    uint32_t unk_142;
    uint32_t unk_146;
    uint8_t unk_14A;
    uint32_t unk_14B;
    uint32_t unk_14F;
    uint32_t unk_153;
    uint32_t unk_157;
    uint8_t unk_15B;
    uint32_t unk_15C;
    uint8_t unk_160;
};
struct __attribute__((packed)) Bss_009B4C08 {
    uint32_t field_00_bits;
    uint8_t unk_04[13];
    uint32_t field_11_bits;
    uint8_t unk_15[13];
    uint32_t field_22_bits;
    uint8_t unk_26[13];
    uint32_t field_33_bits;
    uint8_t unk_37[13];
    uint32_t field_44_bits;
    uint8_t unk_48[13];
    uint32_t unk_55;
    uint8_t unk_59[13];
    uint32_t unk_66;
    uint8_t unk_6A[13];
    uint32_t unk_77;
    uint8_t unk_7B[13];
    uint32_t unk_88;
    uint8_t unk_8C[13];
    uint32_t unk_99;
    uint8_t unk_9D[13];
    uint32_t unk_AA;
    uint8_t unk_AE[13];
    uint32_t unk_BB;
    uint8_t unk_BF[13];
    uint32_t unk_CC;
    uint8_t unk_D0[13];
    uint32_t unk_DD;
    uint8_t unk_E1[13];
    uint32_t unk_EE;
    uint8_t unk_F2[6];
    NfsPtr field_F8;
    uint32_t field_FC;
    uint32_t field_100_bits;
    uint32_t unk_104;
    NfsPtr field_108;
    uint32_t field_10C_bits;
    Bss_009B4C08_110 field_110[6];
    uint8_t unk_956[2];
    uint32_t field_958;
    uint32_t field_95C;
    uint32_t field_960;
    uint32_t field_964;
    uint8_t field_968;
    uint8_t unk_969[3];
    uint32_t field_96C_bits;
    uint32_t field_970_bits;
    uint8_t field_974;
    uint8_t field_975;
    uint8_t unk_976[2];
};
struct __attribute__((packed)) Bss_009B92B0 {
    uint32_t unk_00;
    uint32_t unk_04[31];
    uint8_t unk_80[3];
    uint8_t field_83[173];
};
// 0x0079A9E0 self-links the pairs; 0x00799E60 drains each pair.
struct __attribute__((packed)) Bss_009B9418_LinkPair {
    NfsPtr next;
    NfsPtr previous;
};
static_assert(offsetof(Bss_009B9418_LinkPair, next) == 0);
static_assert(offsetof(Bss_009B9418_LinkPair, previous) == 4);
static_assert(sizeof(Bss_009B9418_LinkPair) == 8);
struct __attribute__((packed)) Bss_009B9418 {
    uint32_t unk_00;
    uint32_t unk_04;
    Bss_009B9418_LinkPair field_08;
    Bss_009B9418_LinkPair field_10;
    uint32_t field_18;
    uint32_t field_1C;
};
static_assert(offsetof(Bss_009B9418, field_08) == 0x08);
static_assert(offsetof(Bss_009B9418, field_10) == 0x10);
static_assert(offsetof(Bss_009B9418, field_18) == 0x18);
static_assert(offsetof(Bss_009B9418, field_1C) == 0x1C);
static_assert(sizeof(Bss_009B9418) == 0x20);
struct __attribute__((packed)) Bss_009B9438 {
    uint32_t field_00;  // 0x0079A9E0 tests low-byte bit 0; 0x0079AA14 updates the DWORD.
    uint8_t unk_04[4];
};
static_assert(offsetof(Bss_009B9438, field_00) == 0);
static_assert(sizeof(Bss_009B9438) == 8);
struct __attribute__((packed)) Bss_009B9E3C {
    NfsPtr field_00;
    uint32_t unk_04[2];
};
struct __attribute__((packed)) Bss_009B9E48 {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_009B9E5D {
    uint8_t unk_00;
    uint8_t unk_01[2];
};
struct __attribute__((packed)) Group_009B9E5C {
    uint8_t bss_009B9E5C;
    Bss_009B9E5D bss_009B9E5D;
};
struct __attribute__((packed)) Bss_009B9E74 {
    uint8_t unk_00;
    uint8_t unk_01[3];
};
struct __attribute__((packed)) Group_009B9E78 {
    uint8_t bss_009B9E78;
    uint8_t bss_009B9E79;
    uint8_t bss_009B9E7A;
    uint8_t bss_009B9E7B;
};
struct __attribute__((packed)) Bss_009B9E8D {
    uint8_t unk_00;
    uint8_t unk_01[14];
    uint32_t unk_0F;
    uint8_t unk_13[8];
    uint32_t field_1B;
    uint8_t unk_1F[4];
};
struct __attribute__((packed)) Group_009B9E8C {
    uint8_t bss_009B9E8C;
    Bss_009B9E8D bss_009B9E8D;
};
struct __attribute__((packed)) Bss_009B9EB1 {
    uint8_t unk_00;
    uint8_t unk_01[6];
};
struct __attribute__((packed)) Group_009B9EB0 {
    uint8_t bss_009B9EB0;
    Bss_009B9EB1 bss_009B9EB1;
};
struct __attribute__((packed)) Bss_009B9EB8 {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_009BA088 {
    uint32_t unk_00;
    uint8_t unk_04;
    uint8_t unk_05;
    uint8_t unk_06;
    uint8_t unk_07;
    uint32_t unk_08;
    uint32_t unk_0C;
    uint32_t unk_10;
    uint32_t unk_14;
    uint32_t unk_18;
    uint32_t unk_1C;
    uint32_t unk_20;
    uint32_t unk_24;
    uint32_t unk_28;
    uint32_t unk_2C;
    uint32_t unk_30;
    uint32_t unk_34;
    uint32_t unk_38;
    uint32_t unk_3C;
    uint32_t unk_40;
    uint32_t unk_44;
    uint32_t unk_48[178];
};
struct __attribute__((packed)) Bss_009BA3A0 {
    uint32_t unk_00;
    uint8_t unk_04;
    uint8_t unk_05;
    uint8_t unk_06;
    uint8_t unk_07;
    uint32_t unk_08;
    uint32_t unk_0C;
    uint32_t unk_10;
    uint32_t unk_14;
    uint32_t unk_18;
    uint32_t unk_1C;
    uint32_t unk_20;
    uint32_t unk_24;
    uint32_t unk_28;
    uint32_t unk_2C;
    uint32_t unk_30;
    uint32_t unk_34;
    uint32_t unk_38;
    uint32_t unk_3C;
    uint8_t unk_40[704];
    uint32_t unk_300;
    uint32_t unk_304;
    uint32_t unk_308;
    uint8_t unk_30C;
    uint8_t unk_30D[3];
    uint32_t unk_310;
    uint8_t unk_314;
    uint8_t unk_315;
    uint8_t unk_316;
    uint8_t unk_317;
    uint32_t unk_318;
    uint32_t unk_31C;
    uint32_t unk_320;
    uint32_t unk_324;
    uint32_t unk_328;
    uint32_t unk_32C;
    uint32_t unk_330;
    uint32_t unk_334;
    uint32_t unk_338;
    uint32_t unk_33C;
    uint32_t unk_340;
    uint32_t unk_344;
    uint32_t unk_348;
    uint32_t unk_34C;
    uint8_t unk_350[704];
    uint32_t unk_610;
    uint32_t unk_614;
    uint32_t unk_618;
    uint8_t unk_61C;
    uint8_t unk_61D[3];
    uint8_t unk_620;
    uint8_t unk_621;
    uint8_t unk_622[2];
    uint32_t unk_624;
    uint32_t unk_628;
    uint8_t unk_62C;
    uint8_t unk_62D;
    uint8_t unk_62E[2];
};
struct __attribute__((packed)) Bss_009BA9D0 {
    uint32_t field_00;
    uint8_t unk_04[16];
};
using Data_008F3254 = NfsPtr[2];
using Data_008F326C = NfsPtr[2];
struct __attribute__((packed)) Data_008F3288 {
    NfsPtr field_00;
    uint32_t unk_04[9];
};
using Data_008F32B4 = NfsPtr[2];
struct __attribute__((packed)) Data_008F32BC_04 {
    uint32_t unk_00;
    NfsPtr field_04[2];
};
struct __attribute__((packed)) Data_008F32BC {
    uint32_t unk_00;
    Data_008F32BC_04 field_04[5];
};
struct __attribute__((packed)) Data_008F3300 {
    uint32_t pingRowKeys[4];
    char text_prefix[16];
};
static_assert(sizeof(Data_008F3300) == 0x20);
static_assert(offsetof(Data_008F3300, text_prefix) == 0x10);
using Data_008F3320 = uint32_t[22];
using Data_008F3378 = uint32_t[3];
using Data_008F3384 = uint32_t[3];
using Data_008F3390 = uint32_t[3];
using Data_008F339C = uint32_t[15];
using Data_008F33D8 = uint32_t[20];
using Data_008F3738 = uint32_t[5];
struct __attribute__((packed)) Data_008F3750 {
    char text[64];
};
struct __attribute__((packed)) Data_008F3790 {
    char text[64];
};
struct __attribute__((packed)) Data_008F37D0 {
    char text[64];
};
struct __attribute__((packed)) Data_008F3948 {
    NfsPtr field_00[18];
    uint32_t unk_48[3];
};
struct __attribute__((packed)) Data_008F399C {
    NfsPtr field_00;
    uint32_t unk_04;
    uint32_t unk_08[4];
    uint32_t unk_18[8];
    uint8_t unk_38[32];
    uint32_t unk_58[4];
    uint8_t unk_68[24];
    uint32_t unk_80[2];
};
using Data_008F3A24 = uint32_t[33];
struct __attribute__((packed)) Data_008F3AAC {
    uint8_t unk_00;
    uint8_t unk_01[3];
};
struct __attribute__((packed)) Data_008F3AB0 {
    float field_00;
    uint8_t unk_04[4];
};
using Data_008F3C1C = uint32_t[9];
struct __attribute__((packed)) Data_008F41C4 {
    uint32_t unk_00;
    NfsPtr field_04;
};
using Data_008F41CC = uint32_t[11];
struct __attribute__((packed)) Data_008F41F8 {
    NfsPtr field_00[48];
    uint32_t unk_C0;
};
struct __attribute__((packed)) Data_008F42EC {
    char text[32];
};
struct __attribute__((packed)) Data_008F430C {
    uint16_t unk_00;
    uint8_t unk_02[2];
};
struct __attribute__((packed)) Data_008F4318 {
    NfsPtr field_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Data_008F48E8 {
    uint32_t unk_00;
    uint32_t unk_04[92];
    uint8_t unk_174[20];
    uint32_t unk_188[60];
    uint8_t unk_278[64];
    uint32_t unk_2B8[281];
    uint8_t unk_71C[3];
};
struct __attribute__((packed)) Data_008F5007 {
    char field_00[6];
    uint8_t unk_06[19];
    uint32_t unk_19;
    uint8_t unk_1D[16];
    uint32_t unk_2D[36];
    uint8_t unk_BD[16];
};
struct __attribute__((packed)) Group_008F48E8 {
    Data_008F48E8 data_008F48E8;
    Data_008F5007 data_008F5007;
};
struct __attribute__((packed)) Data_008F5108 {
    uint32_t unk_00;
    uint32_t unk_04[3];
};
struct __attribute__((packed)) Data_008F5360 {
    uint8_t retainedLayoutPrefix[8];
    uint32_t unk_08;
    uint8_t unk_0C[16];
    uint32_t unk_1C[8];
    uint8_t unk_3C[32];
    uint32_t unk_5C[4];
    uint8_t unk_6C[24];
    uint32_t unk_84[3];
    uint32_t unk_90[36];
};
static_assert(sizeof(Data_008F5360) == 0x120);
struct __attribute__((packed)) Data_008F5790 {
    uint32_t unk_00;
    uint32_t unk_04;
};
struct __attribute__((packed)) Data_008F8688 {
    uint32_t unk_00;
    NfsPtr field_04;
};
struct __attribute__((packed)) Data_008F9414 {
    uint32_t unk_00;
    uint32_t unk_04[5];
};
using Data_008F942C = uint32_t[8];
struct __attribute__((packed)) Data_008FAE44 {
    uint8_t unk_00;
    uint8_t unk_01[3];
};
struct __attribute__((packed)) Data_008FBC94 {
    uint32_t unk_00;
    uint8_t unk_04[128];
};
struct __attribute__((packed)) Data_008FBD1C {
    uint32_t unk_00;
    uint8_t unk_04[176];
    uint32_t unk_B4[3];
    uint32_t unk_C0;
    uint32_t unk_C4[2];
    uint8_t unk_CC[8];
    uint32_t unk_D4;
    uint32_t unk_D8;
    uint32_t unk_DC;
    uint32_t unk_E0;
    uint32_t unk_E4;
    uint32_t unk_E8;
    uint32_t unk_EC;
    uint32_t unk_F0;
    uint32_t unk_F4;
};
struct __attribute__((packed)) Data_0090202C_00 {
    uint32_t unk_00;
    uint32_t unk_04;
};
struct __attribute__((packed)) Data_0090202C {
    Data_0090202C_00 field_00[4];
    uint32_t unk_20;
    uint8_t unk_24;
};
struct __attribute__((packed)) Data_00902051 {
    char field_00[5];
    uint8_t unk_05[2];
    uint32_t unk_07[14];
};
struct __attribute__((packed)) Group_0090202C {
    Data_0090202C data_0090202C;
    Data_00902051 data_00902051;
};
struct __attribute__((packed)) Data_00902090 {
    uint32_t unk_00;
    uint32_t unk_04[3];
};
struct __attribute__((packed)) Data_00904F94 {
    uint32_t unk_00;
    uint32_t unk_04[2];
    uint8_t unk_0C[4];
};
static_assert(sizeof(Data_00904F94) == 0x10);
struct __attribute__((packed)) Data_00905E38 {
    uint32_t unk_00;
    uint32_t unk_04[7];
    uint8_t unk_20[8];
    uint32_t unk_28[15];
};
struct __attribute__((packed)) Data_00905ED8 {
    uint32_t unk_00;
    uint32_t unk_04;
};
struct __attribute__((packed)) Data_0090612C {
    uint32_t unk_00;
    uint32_t unk_04[2];
    NfsPtr field_0C[13];
};
using Data_0090616C = uint32_t[5];
using Data_00906180 = uint32_t[5];
using Data_00906194 = uint32_t[7];
using Data_009061B0 = uint32_t[7];
struct __attribute__((packed)) Rdata_0089424C {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_00899E68 {
    float field_00;
    uint32_t unk_04;
};
struct __attribute__((packed)) Rdata_00899E70 {
    float field_00;
    uint32_t unk_04[18];
    uint8_t unk_4C[20];
    uint32_t unk_60[6];
    uint8_t unk_78[8];
    uint32_t unk_80[5];
    uint8_t unk_94[116];
};
static_assert(sizeof(Rdata_00899E70) == 0x108);
struct __attribute__((packed)) Rdata_0089A250 {
    uint32_t unk_00;
    uint8_t unk_04[4];
    uint32_t unk_08[57];
    uint8_t unk_EC[24];
};
struct __attribute__((packed)) Rdata_0089A360_00 {
    uint32_t unk_00;
    uint32_t unk_04[4];
};
struct __attribute__((packed)) Rdata_0089A360 {
    Rdata_0089A360_00 field_00[15];
    uint32_t unk_12C;
};
struct __attribute__((packed)) Rdata_0089A490 {
    float field_00;
    uint32_t unk_04;
};
using Rdata_0089A498 = uint32_t[4];
using Rdata_0089A4A8 = uint32_t[10];
using Rdata_0089A4D0 = uint32_t[93];
using Rdata_0089A65C = char[28];
struct __attribute__((packed)) Rdata_0089A678 {
    char field_00[23];
    uint8_t unk_17[1];
};
struct __attribute__((packed)) Rdata_0089A690 {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_0089A6A4 {
    char field_00[26];
    uint8_t unk_1A[2];
};
struct __attribute__((packed)) Rdata_0089A6C0 {
    char field_00[21];
    uint8_t unk_15[3];
};
struct __attribute__((packed)) Rdata_0089A6D8 {
    char field_00[23];
    uint8_t unk_17[1];
};
struct __attribute__((packed)) Rdata_0089A6F0 {
    char field_00[23];
    uint8_t unk_17[1];
};
struct __attribute__((packed)) Rdata_0089A708 {
    char field_00[18];
    uint8_t unk_12[2];
};
using Rdata_0089A71C = char[20];
using Rdata_0089A730 = char[20];
using Rdata_0089A744 = char[24];
using Rdata_0089A75C = char[20];
using Rdata_0089A770 = char[20];
struct __attribute__((packed)) Rdata_0089A784 {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_0089A794 {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_0089AA10 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_0089AAF0 {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_0089AAF8 {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_0089AB04 {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_0089AB10 {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_0089AB1C {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_0089AB28 {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_0089AB34 {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_0089AB40 {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_0089AB4C {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_0089AB58 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_0089AB60 {
    char field_00[7];
    uint8_t unk_07[1];
    uint32_t unk_08;
};
struct __attribute__((packed)) Rdata_0089AB6C {
    char field_00[7];
    uint8_t unk_07[1];
    uint32_t unk_08;
};
struct __attribute__((packed)) Rdata_0089AB78 {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_0089AB84 {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_0089AB90 {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_0089AB9C {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_0089ABA8 {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_0089ABB4 {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_0089ABC0 {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_0089ABCC {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_0089ABD4 {
    char field_00[9];
    uint8_t unk_09[3];
    uint32_t unk_0C;
};
using Rdata_0089ABE4 = char[8];
struct __attribute__((packed)) Rdata_0089ABEC {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_0089ABF4 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_0089ABFC {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_0089AC04 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_0089AC0C {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_0089AC14 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_0089AC1C {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_0089AC24 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_0089AC2C {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_0089AC34 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_0089AC3C {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_0089AC44 {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_0089AC50 {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_0089AC5C {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_0089AC68 {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_0089AC74 {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_0089AC88 {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_0089AC9C {
    char field_00[18];
    uint8_t unk_12[2];
};
struct __attribute__((packed)) Rdata_0089ACB0 {
    char field_00[14];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_0089ACC0 {
    char field_00[14];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_0089ACD0 {
    char field_00[14];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_0089ACE0 {
    char field_00[14];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_0089ACF0 {
    char field_00[14];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_0089AD00 {
    char field_00[14];
    uint8_t unk_0E[2];
};
using Rdata_0089AD10 = char[12];
struct __attribute__((packed)) Rdata_0089AD1C {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_0089AD28 {
    char field_00[13];
    uint8_t unk_0D[3];
};
using Rdata_0089AD38 = char[12];
struct __attribute__((packed)) Rdata_0089AD44 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_0089AD50 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_0089AD5C {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_0089AD68 {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_0089AD78 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_0089AD88 {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_0089AD98 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_0089ADA8 {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_0089ADB8 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_0089ADC8 {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_0089ADD8 {
    char field_00[13];
    uint8_t unk_0D[3];
};
using Rdata_0089ADE8 = char[12];
struct __attribute__((packed)) Rdata_0089ADF4 {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_0089AE00 {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_0089AE0C {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_0089AE38 {
    char field_00[27];
    uint8_t unk_1B[1];
};
struct __attribute__((packed)) Rdata_0089AE54 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_0089AE64 {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_0089AE78 {
    char field_00[18];
    uint8_t unk_12[2];
};
struct __attribute__((packed)) Rdata_0089AE8C {
    char field_00[23];
    uint8_t unk_17[1];
};
struct __attribute__((packed)) Rdata_0089AEA4 {
    char field_00[30];
    uint8_t unk_1E[2];
};
using Rdata_0089AEC4 = char[24];
struct __attribute__((packed)) Rdata_0089AEDC {
    char field_00[22];
    uint8_t unk_16[2];
};
struct __attribute__((packed)) Rdata_0089AEF4 {
    char field_00[21];
    uint8_t unk_15[3];
};
using Rdata_0089AF0C = char[20];
struct __attribute__((packed)) Rdata_0089AF20 {
    char field_00[14];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_0089AF30 {
    char field_00[18];
    uint8_t unk_12[2];
};
using Rdata_0089AF44 = char[20];
struct __attribute__((packed)) Rdata_0089AF58 {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_0089AF6C {
    char field_00[22];
    uint8_t unk_16[2];
};
using Rdata_0089AF84 = char[32];
struct __attribute__((packed)) Rdata_0089AFA4 {
    char field_00[22];
    uint8_t unk_16[2];
};
using Rdata_0089AFBC = char[12];
struct __attribute__((packed)) Rdata_0089AFC8 {
    char field_00[26];
    uint8_t unk_1A[2];
};
struct __attribute__((packed)) Rdata_0089AFE4 {
    char field_00[21];
    uint8_t unk_15[3];
};
using Rdata_0089AFFC = char[28];
using Rdata_0089B044 = char[12];
using Rdata_0089B05C = NfsCodePtr[4];
using Rdata_0089B070 = NfsCodePtr[22];
struct __attribute__((packed)) Rdata_0089B0D0 {
    char field_00[15];
    uint8_t field_0F;
};
using Rdata_0089B0E0 = char[20];
struct __attribute__((packed)) Rdata_0089B0F4 {
    char field_00[23];
    uint8_t unk_17[1];
    NfsCodePtr field_18;
};
struct __attribute__((packed)) Rdata_0089B128 {
    char field_00[26];
    uint8_t unk_1A[2];
    NfsCodePtr field_1C;
};
struct __attribute__((packed)) Rdata_0089B148 {
    char field_00[10];
    uint8_t unk_0A[2];
};
using Rdata_0089B154 = char[20];
struct __attribute__((packed)) Rdata_0089B168 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_0089B188 {
    char field_00[14];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_0089B198 {
    char field_00[17];
    uint8_t unk_11[3];
};
using Rdata_0089B1AC = char[16];
struct __attribute__((packed)) Rdata_0089B1BC {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_0089B1D0 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_0089B1DC {
    char field_00[14];
    uint8_t unk_0E[2];
    NfsCodePtr field_10;
};
struct __attribute__((packed)) Rdata_0089B1F0 {
    float field_00;
    char field_04[7];
    uint8_t unk_0B[1];
};
using Rdata_0089B1FC = char[12];
struct __attribute__((packed)) Rdata_0089B208 {
    NfsCodePtr field_00[9];
    uint8_t unk_24[4];
};
using Rdata_0089B230 = NfsCodePtr[31];
struct __attribute__((packed)) Rdata_0089B2AC {
    char field_00[27];
    uint8_t unk_1B[1];
};
struct __attribute__((packed)) Rdata_0089B2C8 {
    char field_00[15];
    uint8_t unk_0F[1];
};
using Rdata_0089B2D8 = char[12];
struct __attribute__((packed)) Rdata_0089B2E4 {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_0089B2F8 {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_0089B304 {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_0089B310 {
    char field_00[13];
    uint8_t unk_0D[3];
    NfsCodePtr field_10[3];
};
struct __attribute__((packed)) Rdata_0089B32C {
    char field_00[8];
    NfsCodePtr field_08[3];
};
struct __attribute__((packed)) Rdata_0089B370 {
    char field_00[5];
    uint8_t unk_05[3];
};
using Rdata_0089B438 = NfsCodePtr[32];
struct __attribute__((packed)) Rdata_0089B4B8 {
    char field_00[8];
    NfsCodePtr field_08[2];
};
struct __attribute__((packed)) Rdata_0089B4D8 {
    char field_00[31];
    uint8_t unk_1F[1];
};
struct __attribute__((packed)) Rdata_0089B4F8 {
    char field_00[51];
    uint8_t unk_33[1];
};
struct __attribute__((packed)) Rdata_0089B52C {
    char field_00[42];
    uint8_t unk_2A[2];
};
using Rdata_0089B558 = char[40];
using Rdata_0089B580 = char[36];
struct __attribute__((packed)) Rdata_0089B5A4 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_0089B5AC {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_0089B5B4 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_0089B5BC {
    char field_00[6];
    uint8_t unk_06[2];
};
using Rdata_0089B5C4 = char[20];
using Rdata_0089B5D8 = char[12];
struct __attribute__((packed)) Rdata_0089B5E4 {
    float field_00;
    NfsCodePtr field_04[5];
};
struct __attribute__((packed)) Rdata_0089B5FC {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_0089B608 {
    char field_00[18];
    uint8_t unk_12[2];
};
struct __attribute__((packed)) Rdata_0089B61C {
    char field_00[9];
    uint8_t unk_09[3];
};
using Rdata_0089B660 = NfsCodePtr[18];
struct __attribute__((packed)) Rdata_0089B6A8 {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_0089B6E0 {
    char field_00[18];
    uint8_t unk_12[2];
    uint32_t unk_14;
};
struct __attribute__((packed)) Rdata_0089B6F8 {
    char field_00[14];
    uint8_t unk_0E[2];
};
using Rdata_0089B708 = char[12];
struct __attribute__((packed)) Rdata_0089B714 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_0089B720 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_0089B72C {
    char field_00[18];
    uint8_t unk_12[2];
};
struct __attribute__((packed)) Rdata_0089B740 {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_0089B74C {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_0089B758 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_0089B760 {
    char field_00[21];
    uint8_t unk_15[3];
};
struct __attribute__((packed)) Rdata_0089B778 {
    char field_00[14];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_0089B788 {
    char field_00[10];
    uint8_t unk_0A[6];
};
struct __attribute__((packed)) Rdata_0089B7A0 {
    double field_00;
    char field_08[18];
    uint8_t unk_1A[6];
};
using Rdata_0089B810 = char[12];
struct __attribute__((packed)) Rdata_0089B81C {
    char field_00[27];
    uint8_t unk_1B[1];
};
struct __attribute__((packed)) Rdata_0089B838 {
    char field_00[25];
    uint8_t unk_19[3];
};
struct __attribute__((packed)) Rdata_0089B854 {
    char field_00[18];
    uint8_t unk_12[2];
};
struct __attribute__((packed)) Rdata_0089B86C {
    float field_00;
    char field_04[13];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_0089B880 {
    char field_00[14];
    uint8_t unk_0E[2];
};
using Rdata_0089B890 = NfsCodePtr[641];
struct __attribute__((packed)) Rdata_0089C294 {
    char field_00[16];
    NfsCodePtr field_10;
};
using Rdata_0089C2D4 = NfsCodePtr[8];
using Rdata_0089C308 = NfsCodePtr[6];
struct __attribute__((packed)) Rdata_0089C320 {
    char field_00[6];
    uint8_t unk_06[2];
    uint32_t unk_08;
};
struct __attribute__((packed)) Rdata_0089C32C {
    char field_00[6];
    uint8_t unk_06[2];
};
using Rdata_0089C334 = NfsCodePtr[25];
using Rdata_0089C3A4 = NfsCodePtr[6];
struct __attribute__((packed)) Rdata_0089C3CC {
    char field_00[15];
    uint8_t unk_0F[1];
    NfsCodePtr field_10[2];
};
struct __attribute__((packed)) Rdata_0089C3E4 {
    char field_00[18];
    uint8_t unk_12[2];
};
using Rdata_0089C3F8 = NfsCodePtr[4];
using Rdata_0089C40C = NfsCodePtr[4];
using Rdata_0089C428 = NfsCodePtr[16];
using Rdata_0089C480 = NfsCodePtr[14];
using Rdata_0089C4C4 = NfsCodePtr[14];
struct __attribute__((packed)) Rdata_0089C4FC {
    char field_00[33];
    uint8_t unk_21[3];
};
using Rdata_0089C520 = NfsCodePtr[30];
using Rdata_0089C598 = char[52];
struct __attribute__((packed)) Rdata_0089C5CC {
    char field_00[37];
    uint8_t unk_25[3];
};
using Rdata_0089C5F4 = NfsCodePtr[42];
using Rdata_0089C69C = char[8];
using Rdata_0089C6A4 = NfsCodePtr[28];
using Rdata_0089C76C = NfsCodePtr[56];
struct __attribute__((packed)) Rdata_0089C84C {
    char field_00[6];
    uint8_t unk_06[6];
};
struct __attribute__((packed)) Rdata_0089C858 {
    NfsCodePtr field_00[30];
    uint32_t unk_78;
};
using Rdata_0089C8E0 = NfsCodePtr[15];
using Rdata_0089C9A4 = NfsCodePtr[14];
using Rdata_0089C9EC = NfsCodePtr[9];
using Rdata_0089CA38 = NfsCodePtr[14];
struct __attribute__((packed)) Rdata_0089CA70 {
    char field_00[41];
    uint8_t unk_29[3];
};
using Rdata_0089CAA0 = NfsCodePtr[84];
struct __attribute__((packed)) Rdata_0089CBF0 {
    char field_00[24];
    NfsCodePtr field_18[2];
};
using Rdata_0089CC18 = char[16];
struct __attribute__((packed)) Rdata_0089CC28 {
    char field_00[21];
    uint8_t unk_15[3];
};
struct __attribute__((packed)) Rdata_0089CC40 {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_0089CC5C {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_0089CC68 {
    char field_00[13];
    uint8_t unk_0D[3];
};
using Rdata_0089CC78 = NfsCodePtr[10];
struct __attribute__((packed)) Rdata_0089CCA0 {
    char field_00[21];
    uint8_t unk_15[3];
};
using Rdata_0089CCB8 = NfsCodePtr[6];
using Rdata_0089CCE0 = NfsCodePtr[9];
struct __attribute__((packed)) Rdata_0089CD24 {
    char field_00[13];
    uint8_t unk_0D[3];
    uint32_t unk_10;
    uint32_t unk_14[4];
    uint8_t unk_24;
};
using Rdata_0089CD49 = char[7];
struct __attribute__((packed)) Group_0089CD24 {
    Rdata_0089CD24 rdata_0089CD24;
    Rdata_0089CD49 rdata_0089CD49;
};
struct __attribute__((packed)) Rdata_0089CD50 {
    char field_00[7];
    uint8_t unk_07[1];
};
using Rdata_0089CD58 = char[20];
struct __attribute__((packed)) Rdata_0089CD6C {
    char field_00[6];
    uint8_t unk_06[6];
};
struct __attribute__((packed)) Rdata_0089CDC8 {
    char field_00[21];
    uint8_t unk_15[3];
};
using Rdata_0089CDE0 = NfsCodePtr[15];
using Rdata_0089CE1C = char[20];
struct __attribute__((packed)) Rdata_0089CE30 {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_0089CE44 {
    char field_00[11];
    uint8_t unk_0B[1];
};
using Rdata_0089CE50 = char[24];
using Rdata_0089CE68 = char[24];
struct __attribute__((packed)) Rdata_0089CE80 {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_0089CE88 {
    char field_00[23];
    uint8_t unk_17[1];
};
struct __attribute__((packed)) Rdata_0089CEA0 {
    char field_00[23];
    uint8_t unk_17[1];
};
struct __attribute__((packed)) Rdata_0089CEB8 {
    char field_00[22];
    uint8_t unk_16[2];
};
using Rdata_0089CED0 = char[20];
using Rdata_0089CEF4 = NfsCodePtr[4];
using Rdata_0089CF60 = NfsCodePtr[4];
using Rdata_0089D204 = NfsCodePtr[15];
struct __attribute__((packed)) Rdata_0089D250 {
    char field_00[13];
    uint8_t unk_0D[3];
};
using Rdata_0089D260 = char[12];
struct __attribute__((packed)) Rdata_0089D26C {
    char field_00[13];
    uint8_t unk_0D[3];
};
using Rdata_0089D27C = char[12];
using Rdata_0089D288 = char[12];
using Rdata_0089D33C = char[8];
using Rdata_0089D344 = NfsCodePtr[9];
struct __attribute__((packed)) Rdata_0089D368 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_0089D370 {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_0089D384 {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_0089D398 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_0089D3A0 {
    char field_00[21];
    uint8_t unk_15[3];
};
using Rdata_0089D3B8 = char[16];
using Rdata_0089D3C8 = char[16];
struct __attribute__((packed)) Rdata_0089D3D8 {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_0089D3E8 {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_0089D3F8 {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_0089D408 {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_0089D464 {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_0089D470 {
    char field_00[10];
    uint8_t unk_0A[2];
};
using Rdata_0089D47C = char[12];
using Rdata_0089D488 = char[12];
struct __attribute__((packed)) Rdata_0089D494 {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_0089D4A0 {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_0089D4AC {
    char field_00[7];
    uint8_t unk_07[1];
};
using Rdata_0089D4CC = char[12];
using Rdata_0089D4D8 = char[16];
using Rdata_0089D4E8 = char[16];
using Rdata_0089D4F8 = NfsCodePtr[6];
struct __attribute__((packed)) Rdata_0089D510 {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_0089D520 {
    char field_00[18];
    uint8_t unk_12[2];
};
struct __attribute__((packed)) Rdata_0089D534 {
    char field_00[14];
    uint8_t unk_0E[2];
};
using Rdata_0089D544 = char[12];
struct __attribute__((packed)) Rdata_0089D568 {
    char field_00[25];
    uint8_t unk_19[3];
};
struct __attribute__((packed)) Rdata_0089D584 {
    char field_00[25];
    uint8_t unk_19[3];
};
struct __attribute__((packed)) Rdata_0089D6E8 {
    char field_00[7];
    uint8_t unk_07[1];
};
using Rdata_0089D6F0 = char[28];
struct __attribute__((packed)) Rdata_0089D70C {
    char field_00[26];
    uint8_t unk_1A[2];
};
struct __attribute__((packed)) Rdata_0089D728 {
    char field_00[31];
    uint8_t unk_1F[1];
};
using Rdata_0089D768 = NfsCodePtr[23];
struct __attribute__((packed)) Rdata_0089D7C4 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_0089D7D0 {
    char field_00[19];
    uint8_t unk_13[1];
};
using Rdata_0089D7E4 = char[8];
struct __attribute__((packed)) Rdata_0089D7EC {
    char field_00[14];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_0089D7FC {
    char field_00[14];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_0089D80C {
    char field_00[30];
    uint8_t unk_1E[2];
};
struct __attribute__((packed)) Rdata_0089D82C {
    char field_00[25];
    uint8_t unk_19[3];
};
struct __attribute__((packed)) Rdata_0089D848 {
    char field_00[25];
    uint8_t unk_19[3];
};
struct __attribute__((packed)) Rdata_0089D864 {
    char field_00[26];
    uint8_t unk_1A[2];
};
struct __attribute__((packed)) Rdata_0089D880 {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_0089D890 {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_0089D89C {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_0089D8A4 {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_0089D8B0 {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_0089D8C0 {
    char field_00[15];
    uint8_t unk_0F[1];
};
using Rdata_0089D8E8 = char[16];
struct __attribute__((packed)) Rdata_0089D8F8 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_0089D924 {
    char field_00[17];
    uint8_t unk_11[3];
};
using Rdata_0089D938 = char[20];
struct __attribute__((packed)) Rdata_0089D94C {
    char field_00[9];
    uint8_t unk_09[3];
};
using Rdata_0089D960 = char[16];
using Rdata_0089D970 = char[20];
struct __attribute__((packed)) Rdata_0089D984 {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_0089D9A8 {
    char field_00[18];
    uint8_t unk_12[2];
};
using Rdata_0089D9BC = char[32];
struct __attribute__((packed)) Rdata_0089DA14 {
    char field_00[10];
    uint8_t unk_0A[2];
};
using Rdata_0089DA20 = char[12];
using Rdata_0089DA2C = char[12];
struct __attribute__((packed)) Rdata_0089DA38 {
    char field_00[14];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_0089DA50 {
    char field_00[6];
    uint8_t field_06;
    uint8_t field_07;
};
using Rdata_0089DA84 = char[8];
struct __attribute__((packed)) Rdata_0089DA8C {
    char field_00[25];
    uint8_t unk_19[3];
};
struct __attribute__((packed)) Rdata_0089DAA8 {
    char field_00[27];
    uint8_t unk_1B[1];
};
struct __attribute__((packed)) Rdata_0089DAC4 {
    char field_00[26];
    uint8_t unk_1A[2];
};
struct __attribute__((packed)) Rdata_0089DAE0 {
    char field_00[12];
    NfsCodePtr field_0C[3];
};
struct __attribute__((packed)) Rdata_0089DAF8 {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_0089DB0C {
    char field_00[11];
    uint8_t unk_0B[1];
};
using Rdata_0089DB18 = char[12];
struct __attribute__((packed)) Rdata_0089DB24 {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_0089DB38 {
    char field_00[7];
    uint8_t unk_07[1];
    uint32_t unk_08;
    uint32_t unk_0C;
};
using Rdata_0089DB84 = char[16];
using Rdata_0089DBA0 = NfsCodePtr[4];
struct __attribute__((packed)) Rdata_0089DBB0 {
    char field_00[17];
    uint8_t unk_11[3];
    NfsCodePtr field_14;
};
using Rdata_0089DBC8 = char[16];
struct __attribute__((packed)) Rdata_0089DBD8 {
    char field_00[15];
    uint8_t unk_0F[1];
};
using Rdata_0089DBE8 = NfsCodePtr[4];
struct __attribute__((packed)) Rdata_0089DC0C {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_0089DC18 {
    char field_00[25];
    uint8_t unk_19[3];
};
using Rdata_0089DC34 = NfsCodePtr[4];
struct __attribute__((packed)) Rdata_0089DC44 {
    char field_00[17];
    uint8_t unk_11[3];
};
using Rdata_0089DC58 = NfsCodePtr[8];
using Rdata_0089DC98 = char[20];
using Rdata_0089DCAC = NfsCodePtr[4];
struct __attribute__((packed)) Rdata_0089DCBC {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_0089DCD4 {
    char field_00[18];
    uint8_t unk_12[2];
};
struct __attribute__((packed)) Rdata_0089DCE8 {
    char field_00[18];
    uint8_t unk_12[2];
};
using Rdata_0089DD1C = NfsCodePtr[5];
struct __attribute__((packed)) Rdata_0089DD30 {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_0089DD40 {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_0089DD50 {
    char field_00[14];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_0089DD60 {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_0089DD6C {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_0089DDA4 {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_0089DDB4 {
    char field_00[23];
    uint8_t unk_17[1];
};
struct __attribute__((packed)) Rdata_0089DDCC {
    char field_00[23];
    uint8_t unk_17[1];
};
struct __attribute__((packed)) Rdata_0089DDF4 {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_0089DE08 {
    char field_00[9];
    uint8_t unk_09[7];
};
struct __attribute__((packed)) Rdata_0089DE18 {
    char field_00[158];
    uint8_t unk_9E[2];
};
struct __attribute__((packed)) Rdata_0089DEB8 {
    char field_00[14];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_0089DEC8 {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_0089DED4 {
    char field_00[22];
    uint8_t unk_16[2];
};
struct __attribute__((packed)) Rdata_0089DEEC {
    char field_00[29];
    uint8_t unk_1D[3];
};
using Rdata_0089DF90 = NfsCodePtr[4];
struct __attribute__((packed)) Rdata_0089DFA4 {
    char field_00[10];
    uint8_t unk_0A[2];
};
using Rdata_0089DFB0 = char[12];
using Rdata_0089DFBC = char[20];
struct __attribute__((packed)) Rdata_0089DFD0 {
    char field_00[11];
    uint8_t unk_0B[1];
};
using Rdata_0089DFDC = char[8];
struct __attribute__((packed)) Rdata_0089DFE4 {
    char field_00[19];
    uint8_t unk_13[1];
};
using Rdata_0089DFF8 = char[16];
struct __attribute__((packed)) Rdata_0089E008 {
    char field_00[25];
    uint8_t unk_19[3];
};
using Rdata_0089E024 = char[28];
struct __attribute__((packed)) Rdata_0089E084 {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_0089E08C {
    char field_00[6];
    uint8_t unk_06[2];
    uint32_t unk_08;
};
struct __attribute__((packed)) Rdata_0089E098 {
    char field_00[11];
    uint8_t unk_0B[1];
};
using Rdata_0089E0A4 = char[12];
using Rdata_0089E0B0 = char[8];
struct __attribute__((packed)) Rdata_0089E0B8 {
    char field_00[10];
    uint8_t unk_0A[2];
};
using Rdata_0089E0C4 = char[12];
using Rdata_0089E134 = NfsCodePtr[9];
using Rdata_0089E158 = char[20];
using Rdata_0089E16C = char[16];
struct __attribute__((packed)) Rdata_0089E194 {
    char field_00[14];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_0089E1A4 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_0089E1B0 {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_0089E1C4 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_0089E1D4 {
    char field_00[18];
    uint8_t unk_12[2];
};
struct __attribute__((packed)) Rdata_0089E1E8 {
    char field_00[10];
    uint8_t unk_0A[2];
};
using Rdata_0089E1F4 = char[8];
struct __attribute__((packed)) Rdata_0089E1FC {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_0089E20C {
    char field_00[14];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_0089E21C {
    char field_00[11];
    uint8_t unk_0B[1];
};
using Rdata_0089E234 = char[16];
struct __attribute__((packed)) Rdata_0089E244 {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_0089E258 {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_0089E27C {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_0089E284 {
    char field_00[23];
    uint8_t unk_17[1];
};
using Rdata_0089E29C = NfsCodePtr[4];
struct __attribute__((packed)) Rdata_0089E2AC {
    char field_00[10];
    uint8_t unk_0A[2];
    NfsCodePtr field_0C[3];
};
struct __attribute__((packed)) Rdata_0089E2E8 {
    char field_00[14];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_0089E2F8 {
    char field_00[14];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_0089E308 {
    char field_00[14];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_0089E318 {
    char field_00[14];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_0089E328 {
    char field_00[14];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_0089E338 {
    char field_00[14];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_0089E348 {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_0089E358 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_0089E360 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_0089E36C {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_0089E378 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_0089E384 {
    char field_00[5];
    uint8_t unk_05[3];
};
using Rdata_0089E398 = NfsCodePtr[4];
using Rdata_0089E3C4 = NfsCodePtr[6];
struct __attribute__((packed)) Rdata_0089E3DC {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_0089E418 {
    char field_00[22];
    uint8_t unk_16[2];
};
using Rdata_0089E43C = char[8];
struct __attribute__((packed)) Rdata_0089E444 {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_0089E44C {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_0089E458 {
    char field_00[8];
    NfsCodePtr field_08;
};
using Rdata_0089E464 = char[8];
using Rdata_0089E46C = char[8];
struct __attribute__((packed)) Rdata_0089E474 {
    char field_00[15];
    uint8_t unk_0F[1];
    NfsCodePtr field_10[3];
};
struct __attribute__((packed)) Rdata_0089E490 {
    char field_00[10];
    uint8_t unk_0A[2];
};
using Rdata_0089E4AC = NfsCodePtr[5];
using Rdata_0089E52C = NfsCodePtr[5];
struct __attribute__((packed)) Rdata_0089E540 {
    char field_00[26];
    uint8_t unk_1A[2];
};
using Rdata_0089E55C = char[12];
struct __attribute__((packed)) Rdata_0089E568 {
    char field_00[21];
    uint8_t unk_15[3];
};
struct __attribute__((packed)) Rdata_0089E580 {
    char field_00[11];
    uint8_t unk_0B[1];
};
using Rdata_0089E58C = NfsCodePtr[20];
struct __attribute__((packed)) Rdata_0089E5F0 {
    char field_00[13];
    uint8_t unk_0D[3];
};
using Rdata_0089E600 = char[16];
struct __attribute__((packed)) Rdata_0089E610 {
    char field_00[19];
    uint8_t unk_13[1];
};
using Rdata_0089E624 = NfsCodePtr[6];
using Rdata_0089E650 = NfsCodePtr[13];
using Rdata_0089E6C0 = char[8];
struct __attribute__((packed)) Rdata_0089E6C8 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_0089E6D4 {
    char field_00[15];
    uint8_t unk_0F[1];
};
using Rdata_0089E6E4 = NfsCodePtr[11];
struct __attribute__((packed)) Rdata_0089E710 {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_0089E71C {
    char field_00[5];
    uint8_t unk_05[3];
};
using Rdata_0089E724 = char[12];
using Rdata_0089E730 = NfsCodePtr[4];
struct __attribute__((packed)) Rdata_0089E740 {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_0089E790 {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_0089E7A0 {
    char field_00[12];
    NfsCodePtr field_0C;
};
struct __attribute__((packed)) Rdata_0089E7C8 {
    char field_00[18];
    uint8_t unk_12[2];
};
struct __attribute__((packed)) Rdata_0089E7EC {
    char field_00[16];
    NfsCodePtr field_10[3];
};
using Rdata_0089E868 = NfsCodePtr[5];
using Rdata_0089E898 = NfsCodePtr[5];
struct __attribute__((packed)) Rdata_0089E8AC {
    char field_00[10];
    uint8_t unk_0A[2];
};
using Rdata_0089E8B8 = NfsCodePtr[11];
struct __attribute__((packed)) Rdata_0089E8E4 {
    char field_00[33];
    uint8_t unk_21[3];
    NfsCodePtr field_24[3];
};
struct __attribute__((packed)) Rdata_0089E914 {
    char field_00[16];
    NfsCodePtr field_10[3];
};
struct __attribute__((packed)) Rdata_0089E930 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_0089E940 {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_0089E954 {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_0089E960 {
    char field_00[10];
    uint8_t unk_0A[2];
};
using Rdata_0089E96C = char[12];
struct __attribute__((packed)) Rdata_0089E978 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_0089E980 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_0089E9A0 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_0089EA18 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_0089EA20 {
    char field_00[17];
    uint8_t unk_11[3];
};
using Rdata_0089EA34 = char[16];
struct __attribute__((packed)) Rdata_0089EA44 {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_0089EA58 {
    char field_00[23];
    uint8_t unk_17[1];
};
struct __attribute__((packed)) Rdata_0089EA70 {
    char field_00[14];
    uint8_t unk_0E[2];
};
using Rdata_0089EA94 = NfsCodePtr[12];
using Rdata_0089EAD4 = NfsCodePtr[5];
struct __attribute__((packed)) Rdata_0089EAE8 {
    char field_00[16];
    NfsCodePtr field_10[3];
};
struct __attribute__((packed)) Rdata_0089EB04 {
    char field_00[27];
    uint8_t unk_1B[1];
};
struct __attribute__((packed)) Rdata_0089EB30 {
    char field_00[29];
    uint8_t unk_1D[3];
};
struct __attribute__((packed)) Rdata_0089EB50 {
    char field_00[13];
    uint8_t unk_0D[3];
};
using Rdata_0089EB68 = char[12];
using Rdata_0089EBA0 = NfsCodePtr[6];
struct __attribute__((packed)) Rdata_0089EBB8 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_0089EBC0 {
    char field_00[14];
    uint8_t unk_0E[2];
};
using Rdata_0089EBEC = char[12];
struct __attribute__((packed)) Rdata_0089EC24 {
    char field_00[17];
    uint8_t unk_11[3];
};
using Rdata_0089EC4C = char[8];
struct __attribute__((packed)) Rdata_0089EC54 {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_0089EC68 {
    char field_00[14];
    uint8_t unk_0E[2];
    NfsCodePtr field_10[3];
};
struct __attribute__((packed)) Rdata_0089EC98 {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_0089ECAC {
    char field_00[16];
    NfsCodePtr field_10[3];
};
struct __attribute__((packed)) Rdata_0089ECDC {
    char field_00[9];
    uint8_t unk_09[3];
};
using Rdata_0089ECE8 = char[16];
struct __attribute__((packed)) Rdata_0089ED50 {
    char field_00[17];
    uint8_t unk_11[3];
};
using Rdata_0089ED8C = NfsCodePtr[12];
using Rdata_0089EDD0 = NfsCodePtr[7];
struct __attribute__((packed)) Rdata_0089EDEC {
    char field_00[18];
    uint8_t unk_12[2];
};
struct __attribute__((packed)) Rdata_0089EE00 {
    char field_00[17];
    uint8_t unk_11[3];
};
using Rdata_0089EE14 = char[16];
using Rdata_0089EE24 = char[20];
struct __attribute__((packed)) Rdata_0089EE38 {
    char field_00[19];
    uint8_t unk_13[1];
};
using Rdata_0089EE4C = char[20];
using Rdata_0089EE60 = char[24];
struct __attribute__((packed)) Rdata_0089EE78 {
    char field_00[23];
    uint8_t unk_17[1];
};
struct __attribute__((packed)) Rdata_0089EE90 {
    char field_00[25];
    uint8_t unk_19[3];
};
using Rdata_0089EED0 = NfsCodePtr[12];
struct __attribute__((packed)) Rdata_0089EF34 {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_0089EF48 {
    char field_00[26];
    uint8_t unk_1A[2];
};
struct __attribute__((packed)) Rdata_0089EF64 {
    char field_00[27];
    uint8_t unk_1B[1];
};
struct __attribute__((packed)) Rdata_0089EF80 {
    float field_00;
    char field_04[19];
    uint8_t unk_17[1];
};
struct __attribute__((packed)) Rdata_0089EF98 {
    char field_00[18];
    uint8_t unk_12[2];
};
struct __attribute__((packed)) Rdata_0089EFAC {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_0089EFC0 {
    char field_00[18];
    uint8_t unk_12[2];
};
struct __attribute__((packed)) Rdata_0089F008 {
    char field_00[14];
    uint8_t unk_0E[2];
};
using Rdata_0089F044 = NfsCodePtr[4];
struct __attribute__((packed)) Rdata_0089F054 {
    char field_00[14];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_0089F064 {
    char field_00[14];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_0089F098 {
    char field_00[14];
    uint8_t unk_0E[2];
    NfsCodePtr field_10[3];
};
struct __attribute__((packed)) Rdata_0089F0B4 {
    char field_00[26];
    uint8_t unk_1A[2];
};
struct __attribute__((packed)) Rdata_0089F0D0 {
    char field_00[26];
    uint8_t unk_1A[2];
};
struct __attribute__((packed)) Rdata_0089F0EC {
    char field_00[26];
    uint8_t unk_1A[2];
};
struct __attribute__((packed)) Rdata_0089F108 {
    char field_00[26];
    uint8_t unk_1A[2];
};
struct __attribute__((packed)) Rdata_0089F124 {
    char field_00[14];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_0089F170 {
    char field_00[17];
    uint8_t unk_11[3];
};
using Rdata_0089F198 = char[12];
struct __attribute__((packed)) Rdata_0089F1B4 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_0089F264 {
    float field_00;
    uint32_t unk_04[3];
};
struct __attribute__((packed)) Rdata_0089F274 {
    float field_00;
    uint32_t unk_04[8];
};
struct __attribute__((packed)) Rdata_0089F298 {
    float field_00;
    uint32_t unk_04[26];
    uint8_t unk_6C[20];
    uint32_t unk_80[6];
    uint8_t unk_98[8];
    uint32_t unk_A0[5];
    uint8_t unk_B4[116];
};
struct __attribute__((packed)) Rdata_0089F3C4 {
    float field_00;
    uint32_t unk_04[2];
};
struct __attribute__((packed)) Rdata_0089F71C {
    float field_00;
    char field_04[15];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_0089F730 {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_0089F744 {
    char field_00[21];
    uint8_t unk_15[3];
};
struct __attribute__((packed)) Rdata_0089F75C {
    char field_00[23];
    uint8_t unk_17[1];
};
struct __attribute__((packed)) Rdata_0089F774 {
    char field_00[31];
    uint8_t unk_1F[1];
};
struct __attribute__((packed)) Rdata_0089F794 {
    char field_00[30];
    uint8_t unk_1E[2];
};
struct __attribute__((packed)) Rdata_0089F7B4 {
    char field_00[14];
    uint8_t unk_0E[2];
};
using Rdata_0089F7C4 = char[24];
struct __attribute__((packed)) Rdata_0089F7DC {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_0089F7EC {
    char field_00[18];
    uint8_t unk_12[2];
};
struct __attribute__((packed)) Rdata_0089F814 {
    char field_00[17];
    uint8_t unk_11[3];
};
using Rdata_0089F828 = char[20];
using Rdata_0089F83C = char[16];
using Rdata_0089F84C = char[16];
struct __attribute__((packed)) Rdata_0089F85C {
    char field_00[14];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_0089F86C {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_0089F87C {
    char field_00[30];
    uint8_t unk_1E[2];
};
struct __attribute__((packed)) Rdata_0089F89C {
    char field_00[14];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_0089F8AC {
    char field_00[34];
    uint8_t unk_22[2];
};
struct __attribute__((packed)) Rdata_0089F8D0 {
    char field_00[25];
    uint8_t unk_19[3];
};
struct __attribute__((packed)) Rdata_0089F8EC {
    char field_00[22];
    uint8_t unk_16[2];
};
struct __attribute__((packed)) Rdata_0089F904 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_0089F914 {
    char field_00[18];
    uint8_t unk_12[2];
};
struct __attribute__((packed)) Rdata_0089F928 {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_0089F934 {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_0089F948 {
    char field_00[10];
    uint8_t unk_0A[2];
};
using Rdata_0089F954 = char[12];
using Rdata_0089F960 = char[20];
struct __attribute__((packed)) Rdata_0089F974 {
    char field_00[11];
    uint8_t unk_0B[1];
};
using Rdata_0089F980 = char[28];
struct __attribute__((packed)) Rdata_0089F99C {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_0089F9B0 {
    char field_00[23];
    uint8_t unk_17[1];
};
struct __attribute__((packed)) Rdata_0089F9C8 {
    char field_00[14];
    uint8_t unk_0E[2];
};
using Rdata_0089F9D8 = char[28];
struct __attribute__((packed)) Rdata_0089F9F4 {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_0089FA08 {
    char field_00[26];
    uint8_t unk_1A[2];
};
using Rdata_0089FA24 = char[20];
struct __attribute__((packed)) Rdata_0089FA38 {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_0089FA4C {
    char field_00[33];
    uint8_t unk_21[3];
};
using Rdata_0089FA70 = char[24];
struct __attribute__((packed)) Rdata_0089FA88 {
    char field_00[31];
    uint8_t unk_1F[1];
};
struct __attribute__((packed)) Rdata_0089FAA8 {
    char field_00[22];
    uint8_t unk_16[2];
};
struct __attribute__((packed)) Rdata_0089FAC0 {
    char field_00[18];
    uint8_t unk_12[2];
};
struct __attribute__((packed)) Rdata_0089FAD4 {
    char field_00[25];
    uint8_t unk_19[3];
};
using Rdata_0089FAF0 = char[12];
struct __attribute__((packed)) Rdata_0089FAFC {
    char field_00[21];
    uint8_t unk_15[3];
};
using Rdata_0089FB14 = char[20];
struct __attribute__((packed)) Rdata_0089FB28 {
    char field_00[26];
    uint8_t unk_1A[2];
};
using Rdata_0089FB44 = char[24];
struct __attribute__((packed)) Rdata_0089FB5C {
    char field_00[22];
    uint8_t unk_16[2];
};
using Rdata_0089FB74 = char[28];
struct __attribute__((packed)) Rdata_0089FB90 {
    char field_00[27];
    uint8_t unk_1B[1];
};
struct __attribute__((packed)) Rdata_0089FBAC {
    char field_00[23];
    uint8_t unk_17[1];
};
struct __attribute__((packed)) Rdata_0089FBDC {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_0089FBEC {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_0089FC14 {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_0089FC24 {
    char field_00[18];
    uint8_t unk_12[2];
};
struct __attribute__((packed)) Rdata_0089FC38 {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_0089FC4C {
    char field_00[21];
    uint8_t unk_15[3];
};
struct __attribute__((packed)) Rdata_0089FC64 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_0089FC6C {
    char field_00[5];
    uint8_t unk_05[3];
    uint32_t unk_08;
};
struct __attribute__((packed)) Rdata_0089FC78 {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_0089FC80 {
    char field_00[5];
    uint8_t unk_05[3];
};
using Rdata_0089FC88 = char[8];
struct __attribute__((packed)) Rdata_0089FC90 {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_0089FC98 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_0089FCA0 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_0089FCA8 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_0089FCB0 {
    char field_00[6];
    uint8_t unk_06[2];
    uint32_t unk_08;
};
struct __attribute__((packed)) Rdata_0089FCBC {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_0089FCC4 {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_0089FCCC {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_0089FCD4 {
    char field_00[6];
    uint8_t unk_06[2];
    uint32_t unk_08;
};
struct __attribute__((packed)) Rdata_0089FCE0 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_0089FCE8 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_0089FCF0 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_0089FCF8 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_0089FD00 {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_0089FD08 {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_0089FD10 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_0089FD18 {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_0089FD20 {
    char field_00[5];
    uint8_t unk_05[3];
    uint32_t unk_08;
};
struct __attribute__((packed)) Rdata_0089FD2C {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_0089FD34 {
    char field_00[5];
    uint8_t unk_05[3];
};
using Rdata_0089FD3C = char[8];
using Rdata_0089FD44 = char[8];
struct __attribute__((packed)) Rdata_0089FD4C {
    char field_00[7];
    uint8_t unk_07[1];
};
using Rdata_0089FD54 = char[8];
struct __attribute__((packed)) Rdata_0089FD5C {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_0089FD64 {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_0089FD6C {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_0089FD74 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_0089FD7C {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_0089FD84 {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_0089FD8C {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_0089FD94 {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_0089FD9C {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_0089FDA4 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_0089FDAC {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_0089FDB4 {
    char field_00[5];
    uint8_t unk_05[3];
    uint32_t unk_08;
};
struct __attribute__((packed)) Rdata_0089FDC0 {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_0089FDC8 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_0089FDD0 {
    char field_00[25];
    uint8_t unk_19[3];
};
struct __attribute__((packed)) Rdata_0089FDEC {
    char field_00[21];
    uint8_t unk_15[3];
};
struct __attribute__((packed)) Rdata_0089FE04 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_0089FE0C {
    char field_00[22];
    uint8_t unk_16[2];
};
using Rdata_0089FE24 = char[8];
struct __attribute__((packed)) Rdata_0089FE2C {
    char field_00[21];
    uint8_t unk_15[3];
};
struct __attribute__((packed)) Rdata_0089FE44 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_0089FE4C {
    char field_00[22];
    uint8_t unk_16[2];
};
using Rdata_0089FE64 = char[8];
using Rdata_0089FE6C = char[20];
struct __attribute__((packed)) Rdata_0089FE80 {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_0089FE88 {
    char field_00[22];
    uint8_t unk_16[2];
};
using Rdata_0089FEA0 = char[8];
struct __attribute__((packed)) Rdata_0089FEA8 {
    char field_00[22];
    uint8_t unk_16[2];
};
using Rdata_0089FEC0 = char[8];
struct __attribute__((packed)) Rdata_0089FEC8 {
    char field_00[21];
    uint8_t unk_15[3];
};
struct __attribute__((packed)) Rdata_0089FEE0 {
    char field_00[21];
    uint8_t unk_15[3];
};
struct __attribute__((packed)) Rdata_0089FEF8 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_0089FF00 {
    char field_00[22];
    uint8_t unk_16[2];
};
using Rdata_0089FF18 = char[8];
struct __attribute__((packed)) Rdata_0089FF20 {
    char field_00[31];
    uint8_t unk_1F[1];
};
struct __attribute__((packed)) Rdata_0089FF40 {
    char field_00[14];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_0089FF50 {
    char field_00[14];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_0089FF60 {
    char field_00[21];
    uint8_t unk_15[3];
};
struct __attribute__((packed)) Rdata_0089FF78 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_0089FF84 {
    char field_00[14];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_0089FF94 {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_0089FFA8 {
    char field_00[21];
    uint8_t unk_15[3];
};
struct __attribute__((packed)) Rdata_0089FFC0 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_0089FFCC {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_0089FFE0 {
    char field_00[21];
    uint8_t unk_15[3];
};
struct __attribute__((packed)) Rdata_0089FFF8 {
    char field_00[18];
    uint8_t unk_12[2];
};
struct __attribute__((packed)) Rdata_008A000C {
    char field_00[22];
    uint8_t unk_16[2];
};
struct __attribute__((packed)) Rdata_008A0024 {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_008A0034 {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_008A0040 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_008A004C {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_008A005C {
    char field_00[17];
    uint8_t unk_11[3];
};
using Rdata_008A0070 = char[12];
using Rdata_008A007C = char[8];
using Rdata_008A0084 = char[12];
using Rdata_008A0090 = char[24];
struct __attribute__((packed)) Rdata_008A00A8 {
    char field_00[13];
    uint8_t unk_0D[3];
};
using Rdata_008A00B8 = char[20];
struct __attribute__((packed)) Rdata_008A00CC {
    char field_00[14];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_008A00DC {
    char field_00[14];
    uint8_t unk_0E[2];
};
using Rdata_008A00EC = char[12];
using Rdata_008A00F8 = char[12];
using Rdata_008A0104 = char[16];
struct __attribute__((packed)) Rdata_008A0114 {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_008A0128 {
    char field_00[14];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_008A0138 {
    char field_00[14];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_008A0148 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_008A0158 {
    char field_00[14];
    uint8_t unk_0E[2];
    uint32_t unk_10[3];
};
struct __attribute__((packed)) Rdata_008A0174 {
    char field_00[18];
    uint8_t unk_12[2];
};
struct __attribute__((packed)) Rdata_008A0188 {
    char field_00[23];
    uint8_t unk_17[1];
};
struct __attribute__((packed)) Rdata_008A01A0 {
    char field_00[18];
    uint8_t unk_12[2];
};
struct __attribute__((packed)) Rdata_008A01B4 {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_008A01C8 {
    char field_00[15];
    uint8_t unk_0F[1];
};
using Rdata_008A01D8 = char[8];
struct __attribute__((packed)) Rdata_008A01E0 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_008A01EC {
    char field_00[22];
    uint8_t unk_16[2];
};
struct __attribute__((packed)) Rdata_008A0204 {
    char field_00[25];
    uint8_t unk_19[3];
};
using Rdata_008A0220 = char[20];
using Rdata_008A0234 = char[20];
struct __attribute__((packed)) Rdata_008A0248 {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_008A025C {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_008A026C {
    char field_00[18];
    uint8_t unk_12[2];
};
struct __attribute__((packed)) Rdata_008A0280 {
    char field_00[17];
    uint8_t unk_11[3];
};
using Rdata_008A02A0 = NfsCodePtr[122];
struct __attribute__((packed)) Rdata_008A0490 {
    char field_00[6];
    uint8_t field_06;
    uint8_t field_07;
};
struct __attribute__((packed)) Rdata_008A04A4 {
    float field_00;
    char field_04[10];
    uint8_t unk_0E[2];
    NfsCodePtr field_10;
};
struct __attribute__((packed)) Rdata_008A04B8 {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_008A04C4 {
    char field_00[22];
    uint8_t unk_16[2];
};
struct __attribute__((packed)) Rdata_008A04DC {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_008A0500 {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_008A0510 {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_008A0524 {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_008A0548 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_008A0554 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008A0568 {
    char field_00[21];
    uint8_t unk_15[3];
};
struct __attribute__((packed)) Rdata_008A0580 {
    char field_00[21];
    uint8_t unk_15[3];
};
using Rdata_008A0598 = char[16];
using Rdata_008A05A8 = char[16];
struct __attribute__((packed)) Rdata_008A05B8 {
    char field_00[11];
    uint8_t unk_0B[1];
};
using Rdata_008A05D0 = char[8];
struct __attribute__((packed)) Rdata_008A05D8 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008A05E0 {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_008A05E8 {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_008A05F4 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_008A0600 {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_008A0610 {
    float field_00;
    char field_04[5];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_008A061C {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008A0624 {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_008A062C {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008A0634 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008A063C {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008A0644 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008A064C {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008A0654 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008A065C {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008A0678 {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_008A06DC {
    char field_00[31];
    uint8_t unk_1F[1];
};
using Rdata_008A071C = NfsCodePtr[15];
struct __attribute__((packed)) Rdata_008A0758 {
    char field_00[22];
    uint8_t unk_16[2];
};
struct __attribute__((packed)) Rdata_008A0770 {
    char field_00[23];
    uint8_t unk_17[1];
};
struct __attribute__((packed)) Rdata_008A0788 {
    char field_00[30];
    uint8_t unk_1E[2];
};
struct __attribute__((packed)) Rdata_008A0B8C {
    char field_00[12];
    NfsCodePtr field_0C[3];
};
struct __attribute__((packed)) Rdata_008A0BAC {
    float field_00;
    char field_04[5];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_008A0BBC {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_008A0BCC {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_008A0BD8 {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_008A0BE8 {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_008A0BF8 {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_008A0C04 {
    char field_00[9];
    uint8_t unk_09[3];
};
using Rdata_008A0C10 = char[8];
struct __attribute__((packed)) Rdata_008A0C18 {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_008A0C24 {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_008A0C2C {
    char field_00[9];
    uint8_t unk_09[3];
};
using Rdata_008A0C38 = char[8];
using Rdata_008A0C40 = char[8];
struct __attribute__((packed)) Rdata_008A0C48 {
    char field_00[7];
    uint8_t field_07;
};
struct __attribute__((packed)) Rdata_008A0C50 {
    char field_00[7];
    uint8_t field_07;
};
struct __attribute__((packed)) Rdata_008A0C58 {
    char field_00[7];
    uint8_t field_07;
};
struct __attribute__((packed)) Rdata_008A0C60 {
    char field_00[7];
    uint8_t field_07;
};
struct __attribute__((packed)) Rdata_008A0C68 {
    char field_00[25];
    uint8_t field_19;
    uint8_t field_1A;
    uint8_t field_1B;
};
struct __attribute__((packed)) Rdata_008A0C84 {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_008A0C90 {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_008A0CA4 {
    char field_00[11];
    uint8_t unk_0B[1];
};
using Rdata_008A0CB0 = char[16];
struct __attribute__((packed)) Rdata_008A0CC0 {
    char field_00[7];
    uint8_t unk_07[1];
};
using Rdata_008A0CC8 = char[8];
struct __attribute__((packed)) Rdata_008A0CD0 {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_008A0CDC {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008A0CE4 {
    char field_00[6];
    uint8_t unk_06[2];
    uint32_t unk_08;
};
struct __attribute__((packed)) Rdata_008A0CF0 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008A0CF8 {
    char field_00[7];
    uint8_t unk_07[1];
};
using Rdata_008A0D00 = char[8];
struct __attribute__((packed)) Rdata_008A0D48 {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_008A0D54 {
    char field_00[5];
    uint8_t unk_05[3];
};
using Rdata_008A0D5C = char[8];
struct __attribute__((packed)) Rdata_008A0D80 {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_008A0D88 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008A0D90 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008A0D98 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_008A0DB4 {
    char field_00[7];
    uint8_t unk_07[1];
};
using Rdata_008A0DD4 = char[12];
struct __attribute__((packed)) Rdata_008A0DE0 {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_008A0DEC {
    char field_00[18];
    uint8_t unk_12[2];
};
struct __attribute__((packed)) Rdata_008A0E00 {
    char field_00[18];
    uint8_t unk_12[2];
};
using Rdata_008A0ECC = NfsCodePtr[12];
struct __attribute__((packed)) Rdata_008A0EFC {
    char field_00[13];
    uint8_t unk_0D[3];
    NfsCodePtr field_10[3];
};
struct __attribute__((packed)) Rdata_008A0F18 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_008A0F24 {
    char field_00[9];
    uint8_t unk_09[3];
};
using Rdata_008A0F30 = NfsCodePtr[7];
struct __attribute__((packed)) Rdata_008A0F4C {
    char field_00[11];
    uint8_t unk_0B[1];
    NfsCodePtr field_0C[3];
};
struct __attribute__((packed)) Rdata_008A0F64 {
    char field_00[12];
    NfsCodePtr field_0C[3];
};
struct __attribute__((packed)) Rdata_008A0F7C {
    char field_00[10];
    uint8_t unk_0A[2];
};
using Rdata_008A0F88 = char[8];
struct __attribute__((packed)) Rdata_008A0F90 {
    char field_00[7];
    uint8_t unk_07[1];
};
using Rdata_008A0F98 = NfsCodePtr[6];
struct __attribute__((packed)) Rdata_008A0FB0 {
    char field_00[11];
    uint8_t unk_0B[1];
};
using Rdata_008A0FBC = NfsCodePtr[12];
struct __attribute__((packed)) Rdata_008A0FEC {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_008A0FF8 {
    char field_00[13];
    uint8_t unk_0D[3];
};
using Rdata_008A1008 = char[12];
struct __attribute__((packed)) Rdata_008A1014 {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_008A1020 {
    char field_00[11];
    uint8_t unk_0B[1];
};
using Rdata_008A102C = char[8];
struct __attribute__((packed)) Rdata_008A1034 {
    char field_00[14];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_008A1058 {
    char field_00[14];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_008A1068 {
    char field_00[34];
    uint8_t unk_22[2];
};
struct __attribute__((packed)) Rdata_008A108C {
    char field_00[27];
    uint8_t unk_1B[1];
};
struct __attribute__((packed)) Rdata_008A10A8 {
    char field_00[34];
    uint8_t unk_22[2];
};
struct __attribute__((packed)) Rdata_008A10CC {
    char field_00[39];
    uint8_t unk_27[1];
};
using Rdata_008A10F4 = char[40];
struct __attribute__((packed)) Rdata_008A111C {
    char field_00[34];
    uint8_t unk_22[2];
    NfsCodePtr field_24[2];
};
struct __attribute__((packed)) Rdata_008A1148 {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_008A1154 {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_008A1160 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008A1168 {
    char field_00[11];
    uint8_t unk_0B[1];
};
using Rdata_008A1174 = char[12];
struct __attribute__((packed)) Rdata_008A1180 {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_008A118C {
    char field_00[10];
    uint8_t unk_0A[2];
};
using Rdata_008A1198 = char[8];
struct __attribute__((packed)) Rdata_008A11A0 {
    char field_00[6];
    uint8_t unk_06[2];
};
using Rdata_008A11A8 = char[8];
using Rdata_008A11B0 = char[12];
struct __attribute__((packed)) Rdata_008A11BC {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_008A11C4 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008A11CC {
    char field_00[9];
    uint8_t unk_09[3];
};
using Rdata_008A11D8 = char[8];
struct __attribute__((packed)) Rdata_008A11E0 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_008A11EC {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008A11F4 {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_008A11FC {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_008A120C {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_008A1214 {
    char field_00[5];
    uint8_t unk_05[3];
};
using Rdata_008A121C = char[8];
struct __attribute__((packed)) Rdata_008A1224 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008A122C {
    char field_00[5];
    uint8_t unk_05[3];
    uint32_t unk_08;
};
struct __attribute__((packed)) Rdata_008A1238 {
    char field_00[9];
    uint8_t field_09;
    uint8_t field_0A;
    uint8_t field_0B;
};
struct __attribute__((packed)) Rdata_008A1244 {
    char field_00[17];
    uint8_t field_11;
    uint8_t field_12;
    uint8_t field_13;
};
struct __attribute__((packed)) Rdata_008A1258 {
    char field_00[17];
    uint8_t field_11;
    uint8_t field_12;
    uint8_t field_13;
};
struct __attribute__((packed)) Rdata_008A126C {
    char field_00[7];
    uint8_t field_07;
};
struct __attribute__((packed)) Rdata_008A1274 {
    char field_00[9];
    uint8_t field_09;
    uint8_t field_0A;
    uint8_t field_0B;
};
using Rdata_008A1280 = char[12];
struct __attribute__((packed)) Rdata_008A128C {
    char field_00[7];
    uint8_t field_07;
};
struct __attribute__((packed)) Rdata_008A1294 {
    char field_00[8];
    NfsCodePtr field_08;
};
using Rdata_008A12B0 = char[12];
struct __attribute__((packed)) Rdata_008A12BC {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_008A12D0 {
    char field_00[21];
    uint8_t unk_15[3];
};
struct __attribute__((packed)) Rdata_008A12E8 {
    char field_00[14];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_008A12F8 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_008A1304 {
    char field_00[15];
    uint8_t unk_0F[1];
};
using Rdata_008A1314 = char[12];
using Rdata_008A1320 = char[20];
using Rdata_008A1348 = NfsCodePtr[4];
struct __attribute__((packed)) Rdata_008A1358 {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_008A136C {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008A1374 {
    char field_00[7];
    uint8_t unk_07[1];
    NfsCodePtr field_08[3];
};
struct __attribute__((packed)) Rdata_008A1388 {
    char field_00[7];
    uint8_t unk_07[1];
};
using Rdata_008A139C = NfsCodePtr[43];
struct __attribute__((packed)) Rdata_008A1448 {
    char field_00[7];
    uint8_t unk_07[1];
};
using Rdata_008A1490 = NfsCodePtr[61];
struct __attribute__((packed)) Rdata_008A159C {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_008A15A8 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_008A15B4 {
    char field_00[6];
    uint8_t unk_06[2];
    NfsCodePtr field_08;
};
struct __attribute__((packed)) Rdata_008A15C0 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008A15C8 {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_008A15D4 {
    char field_00[29];
    uint8_t unk_1D[3];
};
struct __attribute__((packed)) Rdata_008A15F4 {
    char field_00[9];
    uint8_t unk_09[3];
    NfsCodePtr field_0C[3];
};
struct __attribute__((packed)) Rdata_008A160C {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_008A161C {
    char field_00[19];
    uint8_t unk_13[1];
};
using Rdata_008A1630 = char[12];
using Rdata_008A163C = char[16];
struct __attribute__((packed)) Rdata_008A164C {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_008A1658 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_008A1664 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_008A1680 {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_008A1690 {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_008A16A4 {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_008A16B0 {
    char field_00[19];
    uint8_t unk_13[1];
};
using Rdata_008A16C4 = char[12];
using Rdata_008A16D0 = NfsCodePtr[27];
using Rdata_008A173C = char[8];
struct __attribute__((packed)) Rdata_008A1744 {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_008A1750 {
    char field_00[18];
    uint8_t unk_12[2];
};
struct __attribute__((packed)) Rdata_008A1764 {
    char field_00[34];
    uint8_t unk_22[2];
};
struct __attribute__((packed)) Rdata_008A179C {
    char field_00[18];
    uint8_t unk_12[2];
    NfsCodePtr field_14[3];
};
using Rdata_008A17D0 = NfsCodePtr[4];
struct __attribute__((packed)) Rdata_008A17E0 {
    char field_00[23];
    uint8_t unk_17[1];
};
struct __attribute__((packed)) Rdata_008A1810 {
    char field_00[24];
    uint32_t unk_18;
};
struct __attribute__((packed)) Rdata_008A182C {
    char field_00[14];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_008A183C {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_008A1850 {
    char field_00[18];
    uint8_t unk_12[2];
};
struct __attribute__((packed)) Rdata_008A1864 {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_008A1878 {
    char field_00[26];
    uint8_t unk_1A[2];
};
using Rdata_008A18F0 = char[8];
struct __attribute__((packed)) Rdata_008A18F8 {
    char field_00[13];
    uint8_t unk_0D[3];
};
using Rdata_008A1908 = char[12];
using Rdata_008A1914 = char[16];
struct __attribute__((packed)) Rdata_008A1924 {
    char field_00[14];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_008A1934 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_008A1944 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_008A1964 {
    char field_00[10];
    uint8_t unk_0A[2];
};
using Rdata_008A1970 = NfsCodePtr[126];
struct __attribute__((packed)) Rdata_008A1B68 {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_008A1B70 {
    NfsCodePtr field_00[14];
    uint32_t unk_38;
};
struct __attribute__((packed)) Rdata_008A1BAC {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_008A1BC0 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_008A1BD0 {
    char field_00[14];
    uint8_t unk_0E[2];
};
using Rdata_008A1BE0 = char[12];
struct __attribute__((packed)) Rdata_008A1BEC {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008A1BF4 {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_008A1C00 {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_008A1C0C {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_008A1C20 {
    char field_00[18];
    uint8_t unk_12[2];
};
struct __attribute__((packed)) Rdata_008A1C34 {
    char field_00[18];
    uint8_t unk_12[2];
};
using Rdata_008A1C48 = char[16];
struct __attribute__((packed)) Rdata_008A1C84 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_008A1C94 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_008A1CDC {
    char field_00[13];
    uint8_t unk_0D[3];
};
using Rdata_008A1D2C = NfsCodePtr[5];
struct __attribute__((packed)) Rdata_008A1D40 {
    char field_00[22];
    uint8_t unk_16[2];
};
struct __attribute__((packed)) Rdata_008A1D58 {
    char field_00[26];
    uint8_t unk_1A[2];
    NfsCodePtr field_1C[3];
};
struct __attribute__((packed)) Rdata_008A1DA8 {
    char field_00[21];
    uint8_t unk_15[3];
};
struct __attribute__((packed)) Rdata_008A1DC8 {
    char field_00[14];
    uint8_t unk_0E[2];
};
using Rdata_008A1E10 = NfsCodePtr[17];
struct __attribute__((packed)) Rdata_008A1E54 {
    char field_00[14];
    uint8_t unk_0E[2];
};
using Rdata_008A1E64 = char[8];
struct __attribute__((packed)) Rdata_008A1E6C {
    char field_00[19];
    uint8_t unk_13[1];
};
using Rdata_008A1EB8 = char[16];
struct __attribute__((packed)) Rdata_008A1EC8 {
    char field_00[21];
    uint8_t unk_15[3];
};
using Rdata_008A1EE0 = NfsCodePtr[4];
struct __attribute__((packed)) Rdata_008A1EF0 {
    char field_00[21];
    uint8_t unk_15[3];
};
struct __attribute__((packed)) Rdata_008A1F08 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_008A1F14 {
    char field_00[21];
    uint8_t unk_15[3];
};
using Rdata_008A1F2C = NfsCodePtr[23];
struct __attribute__((packed)) Rdata_008A1F88 {
    char field_00[18];
    uint8_t unk_12[2];
};
struct __attribute__((packed)) Rdata_008A1F9C {
    char field_00[25];
    uint8_t unk_19[3];
};
struct __attribute__((packed)) Rdata_008A1FB8 {
    char field_00[22];
    uint8_t unk_16[2];
};
struct __attribute__((packed)) Rdata_008A1FD0 {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_008A1FE0 {
    char field_00[19];
    uint8_t unk_13[1];
};
using Rdata_008A1FF4 = char[20];
struct __attribute__((packed)) Rdata_008A2008 {
    char field_00[19];
    uint8_t unk_13[1];
};
using Rdata_008A201C = char[24];
struct __attribute__((packed)) Rdata_008A2034 {
    char field_00[12];
    NfsCodePtr field_0C[2];
};
struct __attribute__((packed)) Rdata_008A2048 {
    char field_00[14];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_008A2058 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008A2060 {
    char field_00[13];
    uint8_t unk_0D[3];
};
using Rdata_008A2070 = NfsCodePtr[23];
struct __attribute__((packed)) Rdata_008A20CC {
    char field_00[31];
    uint8_t unk_1F[1];
};
struct __attribute__((packed)) Rdata_008A20EC {
    char field_00[30];
    uint8_t unk_1E[2];
};
using Rdata_008A210C = NfsCodePtr[4];
struct __attribute__((packed)) Rdata_008A211C {
    char field_00[25];
    uint8_t unk_19[3];
};
struct __attribute__((packed)) Rdata_008A2138 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_008A2148 {
    char field_00[23];
    uint8_t unk_17[1];
};
using Rdata_008A2160 = NfsCodePtr[4];
using Rdata_008A2170 = char[24];
using Rdata_008A2188 = char[20];
struct __attribute__((packed)) Rdata_008A219C {
    char field_00[14];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_008A21AC {
    char field_00[14];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_008A21BC {
    char field_00[14];
    uint8_t unk_0E[2];
};
using Rdata_008A21CC = NfsCodePtr[4];
struct __attribute__((packed)) Rdata_008A21DC {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_008A21F0 {
    char field_00[14];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_008A2200 {
    char field_00[15];
    uint8_t unk_0F[1];
};
using Rdata_008A2210 = char[12];
using Rdata_008A221C = char[12];
using Rdata_008A2228 = char[16];
struct __attribute__((packed)) Rdata_008A2238 {
    char field_00[13];
    uint8_t unk_0D[3];
};
using Rdata_008A2248 = NfsCodePtr[8];
struct __attribute__((packed)) Rdata_008A2268 {
    char field_00[14];
    uint8_t unk_0E[2];
};
using Rdata_008A2278 = NfsCodePtr[4];
using Rdata_008A2288 = char[20];
struct __attribute__((packed)) Rdata_008A229C {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_008A22AC {
    char field_00[14];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_008A22BC {
    char field_00[15];
    uint8_t unk_0F[1];
};
using Rdata_008A22CC = NfsCodePtr[12];
struct __attribute__((packed)) Rdata_008A22FC {
    char field_00[21];
    uint8_t unk_15[3];
};
struct __attribute__((packed)) Rdata_008A2314 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_008A2324 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_008A2330 {
    char field_00[14];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_008A2340 {
    char field_00[10];
    uint8_t unk_0A[2];
};
using Rdata_008A234C = NfsCodePtr[14];
struct __attribute__((packed)) Rdata_008A2384 {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_008A2398 {
    char field_00[26];
    uint8_t unk_1A[2];
};
struct __attribute__((packed)) Rdata_008A23B4 {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_008A23C8 {
    char field_00[21];
    uint8_t unk_15[3];
};
struct __attribute__((packed)) Rdata_008A23E0 {
    char field_00[21];
    uint8_t unk_15[3];
};
using Rdata_008A23F8 = NfsCodePtr[42];
using Rdata_008A24A0 = char[12];
using Rdata_008A24AC = char[20];
using Rdata_008A24C0 = NfsCodePtr[4];
using Rdata_008A24D0 = char[12];
struct __attribute__((packed)) Rdata_008A24DC {
    char field_00[10];
    uint8_t unk_0A[2];
};
using Rdata_008A24E8 = char[16];
using Rdata_008A24F8 = NfsCodePtr[13];
struct __attribute__((packed)) Rdata_008A252C {
    char field_00[10];
    uint8_t unk_0A[2];
};
using Rdata_008A2538 = NfsCodePtr[12];
using Rdata_008A2568 = char[20];
struct __attribute__((packed)) Rdata_008A257C {
    char field_00[13];
    uint8_t unk_0D[3];
};
using Rdata_008A258C = char[12];
struct __attribute__((packed)) Rdata_008A2598 {
    char field_00[29];
    uint8_t unk_1D[3];
};
using Rdata_008A25B8 = NfsCodePtr[6];
using Rdata_008A25D0 = char[12];
struct __attribute__((packed)) Rdata_008A25E0 {
    char field_00[14];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_008A25F0 {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_008A2604 {
    char field_00[19];
    uint8_t unk_13[1];
    NfsCodePtr field_14[3];
};
struct __attribute__((packed)) Rdata_008A2624 {
    char field_00[9];
    uint8_t unk_09[3];
};
using Rdata_008A2630 = NfsCodePtr[6];
using Rdata_008A2648 = char[20];
struct __attribute__((packed)) Rdata_008A265C {
    char field_00[23];
    uint8_t unk_17[1];
};
struct __attribute__((packed)) Rdata_008A2674 {
    char field_00[14];
    uint8_t unk_0E[2];
};
using Rdata_008A2684 = NfsCodePtr[4];
struct __attribute__((packed)) Rdata_008A2694 {
    char field_00[25];
    uint8_t unk_19[3];
    NfsCodePtr field_1C[3];
};
struct __attribute__((packed)) Rdata_008A26BC {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_008A26E8 {
    char field_00[14];
    uint8_t unk_0E[2];
};
using Rdata_008A26F8 = char[12];
struct __attribute__((packed)) Rdata_008A2704 {
    char field_00[17];
    uint8_t unk_11[3];
};
using Rdata_008A2718 = char[16];
using Rdata_008A2728 = char[12];
using Rdata_008A2734 = char[16];
using Rdata_008A2744 = char[12];
struct __attribute__((packed)) Rdata_008A27A0 {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_008A27A8 {
    char field_00[17];
    uint8_t unk_11[3];
};
using Rdata_008A27BC = char[16];
struct __attribute__((packed)) Rdata_008A29B0 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_008A29C0 {
    char field_00[21];
    uint8_t unk_15[3];
};
struct __attribute__((packed)) Rdata_008A29D8 {
    char field_00[10];
    uint8_t unk_0A[2];
};
using Rdata_008A29E4 = char[16];
struct __attribute__((packed)) Rdata_008A29F4 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_008A2A04 {
    char field_00[14];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_008A2A14 {
    char field_00[15];
    uint8_t unk_0F[1];
};
using Rdata_008A2A24 = char[12];
struct __attribute__((packed)) Rdata_008A2A30 {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_008A2A40 {
    double field_00;
    char field_08[22];
    uint8_t unk_1E[2];
};
using Rdata_008A2A74 = NfsCodePtr[4];
using Rdata_008A2A84 = char[8];
using Rdata_008A2A8C = char[8];
struct __attribute__((packed)) Rdata_008A2A94 {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_008A2B28 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008A2B30 {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_008A2B38 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008A2B40 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008A2B48 {
    char field_00[13];
    uint8_t unk_0D[3];
};
using Rdata_008A2B58 = char[12];
struct __attribute__((packed)) Rdata_008A2B64 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_008A2B74 {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_008A2B80 {
    char field_00[9];
    uint8_t unk_09[3];
    uint32_t unk_0C[5];
};
using Rdata_008A2BA0 = uint32_t[16];
using Rdata_008A2BE8 = uint32_t[11];
using Rdata_008A2C14 = NfsCodePtr[8];
using Rdata_008A2C68 = NfsCodePtr[11];
struct __attribute__((packed)) Rdata_008A2C94 {
    char field_00[15];
    uint8_t unk_0F[1];
};
using Rdata_008A2CA4 = NfsCodePtr[23];
struct __attribute__((packed)) Rdata_008A2D00 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_008A2D0C {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_008A2D18 {
    float field_00;
    char field_04[43];
    uint8_t unk_2F[1];
    NfsCodePtr field_30;
};
struct __attribute__((packed)) Rdata_008A2D4C {
    float field_00;
    NfsCodePtr field_04;
};
struct __attribute__((packed)) Rdata_008A2D54 {
    uint16_t unk_00;
    uint8_t unk_02[2];
};
struct __attribute__((packed)) Rdata_008A2D58 {
    uint8_t unk_00;
    uint8_t unk_01[3];
};
struct __attribute__((packed)) Rdata_008A2D5C {
    char field_00[11];
    uint8_t unk_0B[1];
};
using Rdata_008A2D68 = char[12];
struct __attribute__((packed)) Rdata_008A2D74 {
    char field_00[9];
    uint8_t unk_09[3];
};
using Rdata_008A2D80 = char[12];
struct __attribute__((packed)) Rdata_008A2D8C {
    char field_00[9];
    uint8_t unk_09[3];
};
using Rdata_008A2D98 = char[12];
struct __attribute__((packed)) Rdata_008A2DA4 {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_008A2DB8 {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_008A2DCC {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_008A2DE0 {
    char field_00[9];
    uint8_t unk_09[3];
};
using Rdata_008A2DEC = NfsCodePtr[26];
struct __attribute__((packed)) Rdata_008A2E54 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008A2E5C {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_008A2E68 {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_008A2E70 {
    char field_00[6];
    uint8_t unk_06[2];
};
using Rdata_008A2E78 = char[12];
struct __attribute__((packed)) Rdata_008A2E84 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_008A2E90 {
    char field_00[14];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_008A2EA0 {
    char field_00[21];
    uint8_t unk_15[3];
};
struct __attribute__((packed)) Rdata_008A2EB8 {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_008A2ECC {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_008A2ED8 {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_008A2EE0 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008A2EE8 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008A2EF8 {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_008A2F00 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008A2F08 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_008A2F14 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_008A2F24 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_008A2F30 {
    char field_00[10];
    uint8_t unk_0A[2];
    NfsCodePtr field_0C[2];
};
struct __attribute__((packed)) Rdata_008A2F44 {
    char field_00[11];
    uint8_t unk_0B[1];
};
using Rdata_008A2F50 = char[8];
struct __attribute__((packed)) Rdata_008A2F58 {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_008A2F64 {
    char field_00[11];
    uint8_t unk_0B[1];
};
using Rdata_008A2F70 = char[8];
struct __attribute__((packed)) Rdata_008A2F78 {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_008A2F84 {
    char field_00[5];
    uint8_t unk_05[7];
    uint32_t unk_0C;
};
struct __attribute__((packed)) Rdata_008A6C3C {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_008A7258 {
    char field_00[14];
    uint8_t unk_0E[2];
    NfsCodePtr field_10[2];
};
struct __attribute__((packed)) Rdata_008A7ACC {
    char field_00[23];
    uint8_t unk_17[1];
};
struct __attribute__((packed)) Rdata_008A7AE4 {
    char field_00[26];
    uint8_t unk_1A[2];
};
struct __attribute__((packed)) Rdata_008A8608 {
    char field_00[27];
    uint8_t unk_1B[1];
};
struct __attribute__((packed)) Rdata_008A8624 {
    char field_00[23];
    uint8_t unk_17[1];
};
struct __attribute__((packed)) Rdata_008A863C {
    char field_00[22];
    uint8_t unk_16[2];
};
struct __attribute__((packed)) Rdata_008A8654 {
    char field_00[22];
    uint8_t unk_16[2];
};
struct __attribute__((packed)) Rdata_008A866C {
    char field_00[18];
    uint8_t unk_12[2];
};
struct __attribute__((packed)) Rdata_008A8D30 {
    char field_00[26];
    uint8_t unk_1A[2];
};
struct __attribute__((packed)) Rdata_008A8D4C {
    char field_00[27];
    uint8_t unk_1B[1];
};
using Rdata_008A8DD0 = char[8];
struct __attribute__((packed)) Rdata_008A92A8 {
    char field_00[9];
    uint8_t unk_09[3];
    uint32_t unk_0C[8];
};
struct __attribute__((packed)) Rdata_008ADF48 {
    char field_00[11];
    uint8_t unk_0B[45];
};
struct __attribute__((packed)) Rdata_008AEBAC {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_008AF5D8 {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_008AF5EC {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_008AF5F8 {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_008AF604 {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_008AF610 {
    char field_00[9];
    uint8_t unk_09[3];
};
using Rdata_008AF61C = char[12];
struct __attribute__((packed)) Rdata_008AF628 {
    char field_00[66];
    uint8_t unk_42[2];
};
struct __attribute__((packed)) Rdata_008AF6A0 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008AF6A8 {
    char field_00[50];
    uint8_t unk_32[2];
};
struct __attribute__((packed)) Rdata_008AF6DC {
    char field_00[50];
    uint8_t unk_32[2];
};
struct __attribute__((packed)) Rdata_008AF710 {
    char field_00[50];
    uint8_t unk_32[2];
};
struct __attribute__((packed)) Rdata_008AF744 {
    char field_00[53];
    uint8_t unk_35[3];
};
struct __attribute__((packed)) Rdata_008AF77C {
    char field_00[50];
    uint8_t unk_32[2];
};
struct __attribute__((packed)) Rdata_008AF7B0 {
    char field_00[50];
    uint8_t unk_32[2];
};
struct __attribute__((packed)) Rdata_008AF7E4 {
    char field_00[50];
    uint8_t unk_32[2];
};
struct __attribute__((packed)) Rdata_008AF818 {
    char field_00[50];
    uint8_t unk_32[2];
};
struct __attribute__((packed)) Rdata_008AF84C {
    char field_00[50];
    uint8_t unk_32[2];
};
struct __attribute__((packed)) Rdata_008AF880 {
    char field_00[50];
    uint8_t unk_32[2];
};
struct __attribute__((packed)) Rdata_008AF8B4 {
    char field_00[50];
    uint8_t unk_32[2];
};
struct __attribute__((packed)) Rdata_008AF8E8 {
    char field_00[50];
    uint8_t unk_32[2];
};
struct __attribute__((packed)) Rdata_008AF91C {
    char field_00[50];
    uint8_t unk_32[2];
};
struct __attribute__((packed)) Rdata_008AF950 {
    char field_00[53];
    uint8_t unk_35[3];
};
struct __attribute__((packed)) Rdata_008AFEC0 {
    char field_00[10];
    uint8_t unk_0A[6];
};
struct __attribute__((packed)) Rdata_008B4C4C {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_008B4C58 {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_008B5120 {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_008B5134 {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_008B5148 {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_008B515C {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_008B5164 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008B6948 {
    char field_00[14];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_008B6958 {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_008B6968 {
    char field_00[14];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_008B6978 {
    char field_00[14];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_008B6988 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008B6990 {
    char field_00[18];
    uint8_t unk_12[2];
};
struct __attribute__((packed)) Rdata_008B69A4 {
    char field_00[19];
    uint8_t unk_13[1];
    NfsCodePtr field_14[3];
};
struct __attribute__((packed)) Rdata_008B69D4 {
    char field_00[11];
    uint8_t unk_0B[1];
    NfsCodePtr field_0C[3];
};
struct __attribute__((packed)) Rdata_008B6EC0 {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_008B71E8 {
    float field_00;
    uint32_t unk_04[2];
    uint8_t unk_0C[3];
};
using Rdata_008B71F7 = char[9];
struct __attribute__((packed)) Group_008B71E8 {
    Rdata_008B71E8 rdata_008B71E8;
    Rdata_008B71F7 rdata_008B71F7;
};
struct __attribute__((packed)) Rdata_008B7200 {
    char field_00[15];
    uint8_t unk_0F[1];
};
using Rdata_008B7210 = char[8];
struct __attribute__((packed)) Rdata_008B7218 {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_008B722C {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_008B7240 {
    float field_00;
    NfsCodePtr field_04[2];
};
struct __attribute__((packed)) Rdata_008B724C {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_008B7258 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008B7260 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_008B726C {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_008B7274 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008B727C {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_008B7284 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008B728C {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008B7294 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008B729C {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008B72A4 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008B72AC {
    char field_00[7];
    uint8_t unk_07[1];
    NfsCodePtr field_08;
};
struct __attribute__((packed)) Rdata_008B72B8 {
    char field_00[17];
    uint8_t unk_11[3];
    NfsCodePtr field_14[3];
};
using Rdata_008B72D8 = char[20];
using Rdata_008B72EC = char[8];
using Rdata_008B72F4 = char[8];
using Rdata_008B72FC = char[8];
using Rdata_008B7304 = char[8];
struct __attribute__((packed)) Rdata_008B730C {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008B7314 {
    char field_00[7];
    uint8_t unk_07[1];
    NfsCodePtr field_08[3];
};
struct __attribute__((packed)) Rdata_008B7328 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_008B7334 {
    float field_00;
    char field_04[16];
};
struct __attribute__((packed)) Rdata_008B7348 {
    char field_00[14];
    uint8_t unk_0E[2];
};
using Rdata_008B7358 = char[16];
struct __attribute__((packed)) Rdata_008B7368 {
    char field_00[18];
    uint8_t unk_12[2];
};
struct __attribute__((packed)) Rdata_008B737C {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_008B7390 {
    char field_00[22];
    uint8_t unk_16[2];
};
struct __attribute__((packed)) Rdata_008B73A8 {
    char field_00[15];
    uint8_t unk_0F[1];
};
using Rdata_008B73B8 = char[16];
struct __attribute__((packed)) Rdata_008B73C8 {
    char field_00[23];
    uint8_t unk_17[1];
};
using Rdata_008B73E0 = char[24];
struct __attribute__((packed)) Rdata_008B73F8 {
    char field_00[22];
    uint8_t unk_16[2];
};
struct __attribute__((packed)) Rdata_008B7410 {
    char field_00[17];
    uint8_t unk_11[3];
};
using Rdata_008B7424 = char[16];
struct __attribute__((packed)) Rdata_008B7434 {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_008B74E4 {
    char field_00[16];
    NfsCodePtr field_10[3];
};
using Rdata_008B7500 = char[12];
struct __attribute__((packed)) Rdata_008B750C {
    char field_00[9];
    uint8_t unk_09[3];
};
using Rdata_008B7518 = NfsCodePtr[32];
struct __attribute__((packed)) Rdata_008B75A4 {
    char field_00[11];
    uint8_t unk_0B[1];
    NfsCodePtr field_0C[2];
};
struct __attribute__((packed)) Rdata_008B75C4 {
    char field_00[25];
    uint8_t unk_19[3];
};
using Rdata_008B75E0 = NfsCodePtr[30];
struct __attribute__((packed)) Rdata_008B7658 {
    char field_00[21];
    uint8_t unk_15[3];
};
using Rdata_008B7670 = NfsCodePtr[165];
struct __attribute__((packed)) Rdata_008B79C0 {
    char field_00[15];
    uint8_t unk_0F[1];
    uint32_t unk_10;
    NfsCodePtr field_14[2];
};
struct __attribute__((packed)) Rdata_008B79EC {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_008B7A14 {
    char field_00[10];
    uint8_t unk_0A[2];
};
using Rdata_008B7A20 = char[12];
struct __attribute__((packed)) Rdata_008B7A2C {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008B7A34 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_008B7A40 {
    char field_00[11];
    uint8_t unk_0B[1];
    uint32_t unk_0C;
};
struct __attribute__((packed)) Rdata_008B7A64 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_008B7A78 {
    float field_00;
    char field_04[5];
    uint8_t unk_09[3];
};
using Rdata_008B7A84 = char[12];
struct __attribute__((packed)) Rdata_008B7A90 {
    char field_00[14];
    uint8_t unk_0E[2];
    NfsCodePtr field_10[2];
};
using Rdata_008B7AB8 = char[16];
using Rdata_008B7AC8 = char[16];
struct __attribute__((packed)) Rdata_008B7AD8 {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_008B7AEC {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008B7AF4 {
    char field_00[18];
    uint8_t unk_12[2];
};
struct __attribute__((packed)) Rdata_008B7B08 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008B7B10 {
    char field_00[13];
    uint8_t unk_0D[3];
};
using Rdata_008B7B20 = char[8];
struct __attribute__((packed)) Rdata_008B7B28 {
    char field_00[19];
    uint8_t unk_13[1];
};
using Rdata_008B7B3C = NfsCodePtr[6];
struct __attribute__((packed)) Rdata_008B7B54 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_008B7B60 {
    char field_00[14];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_008B7B70 {
    char field_00[14];
    uint8_t unk_0E[2];
};
using Rdata_008B7B80 = char[12];
struct __attribute__((packed)) Rdata_008B7B8C {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_008B7B9C {
    char field_00[18];
    uint8_t unk_12[2];
};
using Rdata_008B7BB0 = char[16];
struct __attribute__((packed)) Rdata_008B7BC0 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_008B7BD0 {
    char field_00[18];
    uint8_t unk_12[2];
};
struct __attribute__((packed)) Rdata_008B7BE4 {
    char field_00[11];
    uint8_t unk_0B[1];
};
using Rdata_008B7BF0 = char[12];
struct __attribute__((packed)) Rdata_008B7BFC {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_008B7C08 {
    char field_00[13];
    uint8_t unk_0D[3];
};
using Rdata_008B7C18 = char[16];
struct __attribute__((packed)) Rdata_008B7C28 {
    char field_00[18];
    uint8_t unk_12[2];
};
struct __attribute__((packed)) Rdata_008B7C3C {
    char field_00[17];
    uint8_t unk_11[3];
};
using Rdata_008B7C50 = char[12];
using Rdata_008B7C5C = char[12];
struct __attribute__((packed)) Rdata_008B7C68 {
    char field_00[15];
    uint8_t unk_0F[1];
};
using Rdata_008B7C78 = char[20];
struct __attribute__((packed)) Rdata_008B7C8C {
    char field_00[15];
    uint8_t unk_0F[1];
};
using Rdata_008B7C9C = char[12];
struct __attribute__((packed)) Rdata_008B7CA8 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_008B7CB8 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_008B7CC8 {
    char field_00[14];
    uint8_t unk_0E[2];
};
using Rdata_008B7CD8 = char[12];
struct __attribute__((packed)) Rdata_008B7CE4 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_008B7CF4 {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_008B7D00 {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_008B7D0C {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_008B7D18 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_008B7D24 {
    char field_00[13];
    uint8_t unk_0D[3];
};
using Rdata_008B7D34 = char[8];
using Rdata_008B7D3C = NfsCodePtr[6];
struct __attribute__((packed)) Rdata_008B7D74 {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_008B7D94 {
    char field_00[7];
    uint8_t unk_07[1];
    uint32_t unk_08;
};
struct __attribute__((packed)) Rdata_008B7DA0 {
    char field_00[13];
    uint8_t unk_0D[3];
};
using Rdata_008B7DB0 = char[12];
struct __attribute__((packed)) Rdata_008B7DBC {
    char field_00[27];
    uint8_t unk_1B[1];
};
struct __attribute__((packed)) Rdata_008B7DD8 {
    char field_00[19];
    uint8_t unk_13[1];
};
using Rdata_008B7DF8 = NfsCodePtr[25];
using Rdata_008B7E84 = NfsCodePtr[24];
using Rdata_008B7EF8 = NfsCodePtr[19];
struct __attribute__((packed)) Rdata_008B7F44 {
    char field_00[12];
    NfsCodePtr field_0C[3];
};
struct __attribute__((packed)) Rdata_008B7F8C {
    char field_00[17];
    uint8_t unk_11[3];
};
using Rdata_008B7FA0 = NfsCodePtr[23];
using Rdata_008B801C = NfsCodePtr[6];
struct __attribute__((packed)) Rdata_008B8034 {
    char field_00[14];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_008B8044 {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_008B8054 {
    NfsCodePtr field_00[18];
    uint32_t unk_48;
    uint32_t unk_4C;
    NfsCodePtr field_50[2];
    uint32_t unk_58;
    uint32_t unk_5C;
    uint8_t unk_60[8];
    uint32_t unk_68[2];
    uint8_t unk_70[8];
    NfsPtr field_78;
    NfsCodePtr field_7C[2];
};
struct __attribute__((packed)) Rdata_008C2714 {
    char field_00[14];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_008C67D4 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008C67DC {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008C67EC {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Group_008D06D4 {
    uint8_t removed_00[12];  // с 0x008D06D4: снято 1852 байт (removed.txt)
};
struct __attribute__((packed)) Group_008D0E10 {
    uint8_t removed_00[4];  // с 0x008D0E10: снято 36 байт (removed.txt)
};
struct __attribute__((packed)) Group_008D3400 {
    uint8_t removed_00[12];  // с 0x008D3400: снято 44 байт (removed.txt)
};
struct __attribute__((packed)) Group_008D5FBC {
    uint8_t removed_00[4];  // с 0x008D5FBC: снято 4740 байт (removed.txt)
};
struct __attribute__((packed)) Group_008D73CC {
    uint8_t removed_00[4];  // с 0x008D73CC: снято 36 байт (removed.txt)
};
struct __attribute__((packed)) Group_008E6954 {
    uint8_t removed_00[4];  // с 0x008E6954: снято 36 байт (removed.txt)
};
struct __attribute__((packed)) Group_008E713C {
    uint8_t removed_00[4];  // с 0x008E713C: снято 36 байт (removed.txt)
};
struct __attribute__((packed)) Group_008E7160 {
    uint8_t removed_00[12];  // с 0x008E7160: снято 5292 байт (removed.txt)
};
extern NFS_COPY_READONLY Rdata_0089424C rdata_0089424C __asm__("rdata_0089424C");
extern NFS_COPY_READONLY NfsDouble rdata_008942D8 __asm__("rdata_008942D8");
extern NFS_COPY_READONLY float rdata_00899E64 __asm__("rdata_00899E64");
extern NFS_COPY_READONLY Rdata_00899E68 rdata_00899E68 __asm__("rdata_00899E68");
extern NFS_COPY_READONLY Rdata_00899E70 rdata_00899E70 __asm__("rdata_00899E70");
extern NFS_COPY_READONLY Rdata_0089A250 rdata_0089A250 __asm__("rdata_0089A250");
extern NFS_COPY_READONLY uint32_t rdata_0089A354 __asm__("rdata_0089A354");
extern NFS_COPY_READONLY uint32_t rdata_0089A358 __asm__("rdata_0089A358");
extern NFS_COPY_READONLY uint32_t rdata_0089A35C __asm__("rdata_0089A35C");
extern NFS_COPY_READONLY Rdata_0089A360 rdata_0089A360 __asm__("rdata_0089A360");
extern NFS_COPY_READONLY Rdata_0089A490 rdata_0089A490 __asm__("rdata_0089A490");
extern NFS_COPY_READONLY Rdata_0089A498 rdata_0089A498 __asm__("rdata_0089A498");
extern NFS_COPY_READONLY Rdata_0089A4A8 rdata_0089A4A8 __asm__("rdata_0089A4A8");
extern NFS_COPY_READONLY Rdata_0089A4D0 rdata_0089A4D0 __asm__("rdata_0089A4D0");
extern NFS_COPY_READONLY Rdata_0089A65C rdata_0089A65C __asm__("rdata_0089A65C");
extern NFS_COPY_READONLY Rdata_0089A678 rdata_0089A678 __asm__("rdata_0089A678");
extern NFS_COPY_READONLY Rdata_0089A690 rdata_0089A690 __asm__("rdata_0089A690");
extern NFS_COPY_READONLY Rdata_0089A6A4 rdata_0089A6A4 __asm__("rdata_0089A6A4");
extern NFS_COPY_READONLY Rdata_0089A6C0 rdata_0089A6C0 __asm__("rdata_0089A6C0");
extern NFS_COPY_READONLY Rdata_0089A6D8 rdata_0089A6D8 __asm__("rdata_0089A6D8");
extern NFS_COPY_READONLY Rdata_0089A6F0 rdata_0089A6F0 __asm__("rdata_0089A6F0");
extern NFS_COPY_READONLY Rdata_0089A708 rdata_0089A708 __asm__("rdata_0089A708");
extern NFS_COPY_READONLY Rdata_0089A71C rdata_0089A71C __asm__("rdata_0089A71C");
extern NFS_COPY_READONLY Rdata_0089A730 rdata_0089A730 __asm__("rdata_0089A730");
extern NFS_COPY_READONLY Rdata_0089A744 rdata_0089A744 __asm__("rdata_0089A744");
extern NFS_COPY_READONLY Rdata_0089A75C rdata_0089A75C __asm__("rdata_0089A75C");
extern NFS_COPY_READONLY Rdata_0089A770 rdata_0089A770 __asm__("rdata_0089A770");
extern NFS_COPY_READONLY Rdata_0089A784 rdata_0089A784 __asm__("rdata_0089A784");
extern NFS_COPY_READONLY Rdata_0089A794 rdata_0089A794 __asm__("rdata_0089A794");
extern NFS_COPY_READONLY Rdata_0089AA10 rdata_0089AA10 __asm__("rdata_0089AA10");
extern NFS_COPY_READONLY Rdata_0089AAF0 rdata_0089AAF0 __asm__("rdata_0089AAF0");
extern NFS_COPY_READONLY Rdata_0089AAF8 rdata_0089AAF8 __asm__("rdata_0089AAF8");
extern NFS_COPY_READONLY Rdata_0089AB04 rdata_0089AB04 __asm__("rdata_0089AB04");
extern NFS_COPY_READONLY Rdata_0089AB10 rdata_0089AB10 __asm__("rdata_0089AB10");
extern NFS_COPY_READONLY Rdata_0089AB1C rdata_0089AB1C __asm__("rdata_0089AB1C");
extern NFS_COPY_READONLY Rdata_0089AB28 rdata_0089AB28 __asm__("rdata_0089AB28");
extern NFS_COPY_READONLY Rdata_0089AB34 rdata_0089AB34 __asm__("rdata_0089AB34");
extern NFS_COPY_READONLY Rdata_0089AB40 rdata_0089AB40 __asm__("rdata_0089AB40");
extern NFS_COPY_READONLY Rdata_0089AB4C rdata_0089AB4C __asm__("rdata_0089AB4C");
extern NFS_COPY_READONLY Rdata_0089AB58 rdata_0089AB58 __asm__("rdata_0089AB58");
extern NFS_COPY_READONLY Rdata_0089AB60 rdata_0089AB60 __asm__("rdata_0089AB60");
extern NFS_COPY_READONLY Rdata_0089AB6C rdata_0089AB6C __asm__("rdata_0089AB6C");
extern NFS_COPY_READONLY Rdata_0089AB78 rdata_0089AB78 __asm__("rdata_0089AB78");
extern NFS_COPY_READONLY Rdata_0089AB84 rdata_0089AB84 __asm__("rdata_0089AB84");
extern NFS_COPY_READONLY Rdata_0089AB90 rdata_0089AB90 __asm__("rdata_0089AB90");
extern NFS_COPY_READONLY Rdata_0089AB9C rdata_0089AB9C __asm__("rdata_0089AB9C");
extern NFS_COPY_READONLY Rdata_0089ABA8 rdata_0089ABA8 __asm__("rdata_0089ABA8");
extern NFS_COPY_READONLY Rdata_0089ABB4 rdata_0089ABB4 __asm__("rdata_0089ABB4");
extern NFS_COPY_READONLY Rdata_0089ABC0 rdata_0089ABC0 __asm__("rdata_0089ABC0");
extern NFS_COPY_READONLY Rdata_0089ABCC rdata_0089ABCC __asm__("rdata_0089ABCC");
extern NFS_COPY_READONLY Rdata_0089ABD4 rdata_0089ABD4 __asm__("rdata_0089ABD4");
extern NFS_COPY_READONLY Rdata_0089ABE4 rdata_0089ABE4 __asm__("rdata_0089ABE4");
extern NFS_COPY_READONLY Rdata_0089ABEC rdata_0089ABEC __asm__("rdata_0089ABEC");
extern NFS_COPY_READONLY Rdata_0089ABF4 rdata_0089ABF4 __asm__("rdata_0089ABF4");
extern NFS_COPY_READONLY Rdata_0089ABFC rdata_0089ABFC __asm__("rdata_0089ABFC");
extern NFS_COPY_READONLY Rdata_0089AC04 rdata_0089AC04 __asm__("rdata_0089AC04");
extern NFS_COPY_READONLY Rdata_0089AC0C rdata_0089AC0C __asm__("rdata_0089AC0C");
extern NFS_COPY_READONLY Rdata_0089AC14 rdata_0089AC14 __asm__("rdata_0089AC14");
extern NFS_COPY_READONLY Rdata_0089AC1C rdata_0089AC1C __asm__("rdata_0089AC1C");
extern NFS_COPY_READONLY Rdata_0089AC24 rdata_0089AC24 __asm__("rdata_0089AC24");
extern NFS_COPY_READONLY Rdata_0089AC2C rdata_0089AC2C __asm__("rdata_0089AC2C");
extern NFS_COPY_READONLY Rdata_0089AC34 rdata_0089AC34 __asm__("rdata_0089AC34");
extern NFS_COPY_READONLY Rdata_0089AC3C rdata_0089AC3C __asm__("rdata_0089AC3C");
extern NFS_COPY_READONLY Rdata_0089AC44 rdata_0089AC44 __asm__("rdata_0089AC44");
extern NFS_COPY_READONLY Rdata_0089AC50 rdata_0089AC50 __asm__("rdata_0089AC50");
extern NFS_COPY_READONLY Rdata_0089AC5C rdata_0089AC5C __asm__("rdata_0089AC5C");
extern NFS_COPY_READONLY Rdata_0089AC68 rdata_0089AC68 __asm__("rdata_0089AC68");
extern NFS_COPY_READONLY Rdata_0089AC74 rdata_0089AC74 __asm__("rdata_0089AC74");
extern NFS_COPY_READONLY Rdata_0089AC88 rdata_0089AC88 __asm__("rdata_0089AC88");
extern NFS_COPY_READONLY Rdata_0089AC9C rdata_0089AC9C __asm__("rdata_0089AC9C");
extern NFS_COPY_READONLY Rdata_0089ACB0 rdata_0089ACB0 __asm__("rdata_0089ACB0");
extern NFS_COPY_READONLY Rdata_0089ACC0 rdata_0089ACC0 __asm__("rdata_0089ACC0");
extern NFS_COPY_READONLY Rdata_0089ACD0 rdata_0089ACD0 __asm__("rdata_0089ACD0");
extern NFS_COPY_READONLY Rdata_0089ACE0 rdata_0089ACE0 __asm__("rdata_0089ACE0");
extern NFS_COPY_READONLY Rdata_0089ACF0 rdata_0089ACF0 __asm__("rdata_0089ACF0");
extern NFS_COPY_READONLY Rdata_0089AD00 rdata_0089AD00 __asm__("rdata_0089AD00");
extern NFS_COPY_READONLY Rdata_0089AD10 rdata_0089AD10 __asm__("rdata_0089AD10");
extern NFS_COPY_READONLY Rdata_0089AD1C rdata_0089AD1C __asm__("rdata_0089AD1C");
extern NFS_COPY_READONLY Rdata_0089AD28 rdata_0089AD28 __asm__("rdata_0089AD28");
extern NFS_COPY_READONLY Rdata_0089AD38 rdata_0089AD38 __asm__("rdata_0089AD38");
extern NFS_COPY_READONLY Rdata_0089AD44 rdata_0089AD44 __asm__("rdata_0089AD44");
extern NFS_COPY_READONLY Rdata_0089AD50 rdata_0089AD50 __asm__("rdata_0089AD50");
extern NFS_COPY_READONLY Rdata_0089AD5C rdata_0089AD5C __asm__("rdata_0089AD5C");
extern NFS_COPY_READONLY Rdata_0089AD68 rdata_0089AD68 __asm__("rdata_0089AD68");
extern NFS_COPY_READONLY Rdata_0089AD78 rdata_0089AD78 __asm__("rdata_0089AD78");
extern NFS_COPY_READONLY Rdata_0089AD88 rdata_0089AD88 __asm__("rdata_0089AD88");
extern NFS_COPY_READONLY Rdata_0089AD98 rdata_0089AD98 __asm__("rdata_0089AD98");
extern NFS_COPY_READONLY Rdata_0089ADA8 rdata_0089ADA8 __asm__("rdata_0089ADA8");
extern NFS_COPY_READONLY Rdata_0089ADB8 rdata_0089ADB8 __asm__("rdata_0089ADB8");
extern NFS_COPY_READONLY Rdata_0089ADC8 rdata_0089ADC8 __asm__("rdata_0089ADC8");
extern NFS_COPY_READONLY Rdata_0089ADD8 rdata_0089ADD8 __asm__("rdata_0089ADD8");
extern NFS_COPY_READONLY Rdata_0089ADE8 rdata_0089ADE8 __asm__("rdata_0089ADE8");
extern NFS_COPY_READONLY Rdata_0089ADF4 rdata_0089ADF4 __asm__("rdata_0089ADF4");
extern NFS_COPY_READONLY Rdata_0089AE00 rdata_0089AE00 __asm__("rdata_0089AE00");
extern NFS_COPY_READONLY Rdata_0089AE0C rdata_0089AE0C __asm__("rdata_0089AE0C");
extern NFS_COPY_READONLY Rdata_0089AE38 rdata_0089AE38 __asm__("rdata_0089AE38");
extern NFS_COPY_READONLY Rdata_0089AE54 rdata_0089AE54 __asm__("rdata_0089AE54");
extern NFS_COPY_READONLY Rdata_0089AE64 rdata_0089AE64 __asm__("rdata_0089AE64");
extern NFS_COPY_READONLY Rdata_0089AE78 rdata_0089AE78 __asm__("rdata_0089AE78");
extern NFS_COPY_READONLY Rdata_0089AE8C rdata_0089AE8C __asm__("rdata_0089AE8C");
extern NFS_COPY_READONLY Rdata_0089AEA4 rdata_0089AEA4 __asm__("rdata_0089AEA4");
extern NFS_COPY_READONLY Rdata_0089AEC4 rdata_0089AEC4 __asm__("rdata_0089AEC4");
extern NFS_COPY_READONLY Rdata_0089AEDC rdata_0089AEDC __asm__("rdata_0089AEDC");
extern NFS_COPY_READONLY Rdata_0089AEF4 rdata_0089AEF4 __asm__("rdata_0089AEF4");
extern NFS_COPY_READONLY Rdata_0089AF0C rdata_0089AF0C __asm__("rdata_0089AF0C");
extern NFS_COPY_READONLY Rdata_0089AF20 rdata_0089AF20 __asm__("rdata_0089AF20");
extern NFS_COPY_READONLY Rdata_0089AF30 rdata_0089AF30 __asm__("rdata_0089AF30");
extern NFS_COPY_READONLY Rdata_0089AF44 rdata_0089AF44 __asm__("rdata_0089AF44");
extern NFS_COPY_READONLY Rdata_0089AF58 rdata_0089AF58 __asm__("rdata_0089AF58");
extern NFS_COPY_READONLY Rdata_0089AF6C rdata_0089AF6C __asm__("rdata_0089AF6C");
extern NFS_COPY_READONLY Rdata_0089AF84 rdata_0089AF84 __asm__("rdata_0089AF84");
extern NFS_COPY_READONLY Rdata_0089AFA4 rdata_0089AFA4 __asm__("rdata_0089AFA4");
extern NFS_COPY_READONLY Rdata_0089AFBC rdata_0089AFBC __asm__("rdata_0089AFBC");
extern NFS_COPY_READONLY Rdata_0089AFC8 rdata_0089AFC8 __asm__("rdata_0089AFC8");
extern NFS_COPY_READONLY Rdata_0089AFE4 rdata_0089AFE4 __asm__("rdata_0089AFE4");
extern NFS_COPY_READONLY Rdata_0089AFFC rdata_0089AFFC __asm__("rdata_0089AFFC");
extern NFS_COPY_READONLY Rdata_0089B044 rdata_0089B044 __asm__("rdata_0089B044");
extern NFS_COPY_READONLY float rdata_0089B054 __asm__("rdata_0089B054");
extern NFS_COPY_READONLY float rdata_0089B058 __asm__("rdata_0089B058");
extern NFS_COPY_READONLY Rdata_0089B05C rdata_0089B05C __asm__("rdata_0089B05C");
extern NFS_COPY_READONLY float rdata_0089B06C __asm__("rdata_0089B06C");
extern NFS_COPY_READONLY Rdata_0089B070 rdata_0089B070 __asm__("rdata_0089B070");
extern NFS_COPY_READONLY Rdata_0089B0D0 rdata_0089B0D0 __asm__("rdata_0089B0D0");
extern NFS_COPY_READONLY Rdata_0089B0E0 rdata_0089B0E0 __asm__("rdata_0089B0E0");
extern NFS_COPY_READONLY Rdata_0089B0F4 rdata_0089B0F4 __asm__("rdata_0089B0F4");
extern NFS_COPY_READONLY Rdata_0089B128 rdata_0089B128 __asm__("rdata_0089B128");
extern NFS_COPY_READONLY Rdata_0089B148 rdata_0089B148 __asm__("rdata_0089B148");
extern NFS_COPY_READONLY Rdata_0089B154 rdata_0089B154 __asm__("rdata_0089B154");
extern NFS_COPY_READONLY Rdata_0089B168 rdata_0089B168 __asm__("rdata_0089B168");
extern NFS_COPY_READONLY Rdata_0089B188 rdata_0089B188 __asm__("rdata_0089B188");
extern NFS_COPY_READONLY Rdata_0089B198 rdata_0089B198 __asm__("rdata_0089B198");
extern NFS_COPY_READONLY Rdata_0089B1AC rdata_0089B1AC __asm__("rdata_0089B1AC");
extern NFS_COPY_READONLY Rdata_0089B1BC rdata_0089B1BC __asm__("rdata_0089B1BC");
extern NFS_COPY_READONLY Rdata_0089B1D0 rdata_0089B1D0 __asm__("rdata_0089B1D0");
extern NFS_COPY_READONLY Rdata_0089B1DC rdata_0089B1DC __asm__("rdata_0089B1DC");
extern NFS_COPY_READONLY Rdata_0089B1F0 rdata_0089B1F0 __asm__("rdata_0089B1F0");
extern NFS_COPY_READONLY Rdata_0089B1FC rdata_0089B1FC __asm__("rdata_0089B1FC");
extern NFS_COPY_READONLY Rdata_0089B208 rdata_0089B208 __asm__("rdata_0089B208");
extern NFS_COPY_READONLY Rdata_0089B230 rdata_0089B230 __asm__("rdata_0089B230");
extern NFS_COPY_READONLY Rdata_0089B2AC rdata_0089B2AC __asm__("rdata_0089B2AC");
extern NFS_COPY_READONLY Rdata_0089B2C8 rdata_0089B2C8 __asm__("rdata_0089B2C8");
extern NFS_COPY_READONLY Rdata_0089B2D8 rdata_0089B2D8 __asm__("rdata_0089B2D8");
extern NFS_COPY_READONLY Rdata_0089B2E4 rdata_0089B2E4 __asm__("rdata_0089B2E4");
extern NFS_COPY_READONLY Rdata_0089B2F8 rdata_0089B2F8 __asm__("rdata_0089B2F8");
extern NFS_COPY_READONLY Rdata_0089B304 rdata_0089B304 __asm__("rdata_0089B304");
extern NFS_COPY_READONLY Rdata_0089B310 rdata_0089B310 __asm__("rdata_0089B310");
extern NFS_COPY_READONLY Rdata_0089B32C rdata_0089B32C __asm__("rdata_0089B32C");
extern NFS_COPY_READONLY Rdata_0089B370 rdata_0089B370 __asm__("rdata_0089B370");
extern NFS_COPY_READONLY Rdata_0089B438 rdata_0089B438 __asm__("rdata_0089B438");
extern NFS_COPY_READONLY Rdata_0089B4B8 rdata_0089B4B8 __asm__("rdata_0089B4B8");
extern NFS_COPY_READONLY Rdata_0089B4D8 rdata_0089B4D8 __asm__("rdata_0089B4D8");
extern NFS_COPY_READONLY Rdata_0089B4F8 rdata_0089B4F8 __asm__("rdata_0089B4F8");
extern NFS_COPY_READONLY Rdata_0089B52C rdata_0089B52C __asm__("rdata_0089B52C");
extern NFS_COPY_READONLY Rdata_0089B558 rdata_0089B558 __asm__("rdata_0089B558");
extern NFS_COPY_READONLY Rdata_0089B580 rdata_0089B580 __asm__("rdata_0089B580");
extern NFS_COPY_READONLY Rdata_0089B5A4 rdata_0089B5A4 __asm__("rdata_0089B5A4");
extern NFS_COPY_READONLY Rdata_0089B5AC rdata_0089B5AC __asm__("rdata_0089B5AC");
extern NFS_COPY_READONLY Rdata_0089B5B4 rdata_0089B5B4 __asm__("rdata_0089B5B4");
extern NFS_COPY_READONLY Rdata_0089B5BC rdata_0089B5BC __asm__("rdata_0089B5BC");
extern NFS_COPY_READONLY Rdata_0089B5C4 rdata_0089B5C4 __asm__("rdata_0089B5C4");
extern NFS_COPY_READONLY Rdata_0089B5D8 rdata_0089B5D8 __asm__("rdata_0089B5D8");
extern NFS_COPY_READONLY Rdata_0089B5E4 rdata_0089B5E4 __asm__("rdata_0089B5E4");
extern NFS_COPY_READONLY Rdata_0089B5FC rdata_0089B5FC __asm__("rdata_0089B5FC");
extern NFS_COPY_READONLY Rdata_0089B608 rdata_0089B608 __asm__("rdata_0089B608");
extern NFS_COPY_READONLY Rdata_0089B61C rdata_0089B61C __asm__("rdata_0089B61C");
extern NFS_COPY_READONLY Rdata_0089B660 rdata_0089B660 __asm__("rdata_0089B660");
extern NFS_COPY_READONLY Rdata_0089B6A8 rdata_0089B6A8 __asm__("rdata_0089B6A8");
extern NFS_COPY_READONLY Rdata_0089B6E0 rdata_0089B6E0 __asm__("rdata_0089B6E0");
extern NFS_COPY_READONLY Rdata_0089B6F8 rdata_0089B6F8 __asm__("rdata_0089B6F8");
extern NFS_COPY_READONLY Rdata_0089B708 rdata_0089B708 __asm__("rdata_0089B708");
extern NFS_COPY_READONLY Rdata_0089B714 rdata_0089B714 __asm__("rdata_0089B714");
extern NFS_COPY_READONLY Rdata_0089B720 rdata_0089B720 __asm__("rdata_0089B720");
extern NFS_COPY_READONLY Rdata_0089B72C rdata_0089B72C __asm__("rdata_0089B72C");
extern NFS_COPY_READONLY Rdata_0089B740 rdata_0089B740 __asm__("rdata_0089B740");
extern NFS_COPY_READONLY Rdata_0089B74C rdata_0089B74C __asm__("rdata_0089B74C");
extern NFS_COPY_READONLY Rdata_0089B758 rdata_0089B758 __asm__("rdata_0089B758");
extern NFS_COPY_READONLY Rdata_0089B760 rdata_0089B760 __asm__("rdata_0089B760");
extern NFS_COPY_READONLY Rdata_0089B778 rdata_0089B778 __asm__("rdata_0089B778");
extern NFS_COPY_READONLY Rdata_0089B788 rdata_0089B788 __asm__("rdata_0089B788");
extern NFS_COPY_READONLY NfsDouble rdata_0089B798 __asm__("rdata_0089B798");
extern NFS_COPY_READONLY Rdata_0089B7A0 rdata_0089B7A0 __asm__("rdata_0089B7A0");
extern NFS_COPY_READONLY Rdata_0089B810 rdata_0089B810 __asm__("rdata_0089B810");
extern NFS_COPY_READONLY Rdata_0089B81C rdata_0089B81C __asm__("rdata_0089B81C");
extern NFS_COPY_READONLY Rdata_0089B838 rdata_0089B838 __asm__("rdata_0089B838");
extern NFS_COPY_READONLY Rdata_0089B854 rdata_0089B854 __asm__("rdata_0089B854");
extern NFS_COPY_READONLY float rdata_0089B868 __asm__("rdata_0089B868");
extern NFS_COPY_READONLY Rdata_0089B86C rdata_0089B86C __asm__("rdata_0089B86C");
extern NFS_COPY_READONLY Rdata_0089B880 rdata_0089B880 __asm__("rdata_0089B880");
extern NFS_COPY_READONLY Rdata_0089B890 rdata_0089B890 __asm__("rdata_0089B890");
extern NFS_COPY_READONLY Rdata_0089C294 rdata_0089C294 __asm__("rdata_0089C294");
extern NFS_COPY_READONLY Rdata_0089C2D4 rdata_0089C2D4 __asm__("rdata_0089C2D4");
extern NFS_COPY_READONLY Rdata_0089C308 rdata_0089C308 __asm__("rdata_0089C308");
extern NFS_COPY_READONLY Rdata_0089C320 rdata_0089C320 __asm__("rdata_0089C320");
extern NFS_COPY_READONLY Rdata_0089C32C rdata_0089C32C __asm__("rdata_0089C32C");
extern NFS_COPY_READONLY Rdata_0089C334 rdata_0089C334 __asm__("rdata_0089C334");
extern NFS_COPY_READONLY Rdata_0089C3A4 rdata_0089C3A4 __asm__("rdata_0089C3A4");
extern NFS_COPY_READONLY Rdata_0089C3CC rdata_0089C3CC __asm__("rdata_0089C3CC");
extern NFS_COPY_READONLY Rdata_0089C3E4 rdata_0089C3E4 __asm__("rdata_0089C3E4");
extern NFS_COPY_READONLY Rdata_0089C3F8 rdata_0089C3F8 __asm__("rdata_0089C3F8");
extern NFS_COPY_READONLY float rdata_0089C408 __asm__("rdata_0089C408");
extern NFS_COPY_READONLY Rdata_0089C40C rdata_0089C40C __asm__("rdata_0089C40C");
extern NFS_COPY_READONLY Rdata_0089C428 rdata_0089C428 __asm__("rdata_0089C428");
extern NFS_COPY_READONLY Rdata_0089C480 rdata_0089C480 __asm__("rdata_0089C480");
extern NFS_COPY_READONLY Rdata_0089C4C4 rdata_0089C4C4 __asm__("rdata_0089C4C4");
extern NFS_COPY_READONLY Rdata_0089C4FC rdata_0089C4FC __asm__("rdata_0089C4FC");
extern NFS_COPY_READONLY Rdata_0089C520 rdata_0089C520 __asm__("rdata_0089C520");
extern NFS_COPY_READONLY Rdata_0089C598 rdata_0089C598 __asm__("rdata_0089C598");
extern NFS_COPY_READONLY Rdata_0089C5CC rdata_0089C5CC __asm__("rdata_0089C5CC");
extern NFS_COPY_READONLY Rdata_0089C5F4 rdata_0089C5F4 __asm__("rdata_0089C5F4");
extern NFS_COPY_READONLY Rdata_0089C69C rdata_0089C69C __asm__("rdata_0089C69C");
extern NFS_COPY_READONLY Rdata_0089C6A4 rdata_0089C6A4 __asm__("rdata_0089C6A4");
extern NFS_COPY_READONLY Rdata_0089C76C rdata_0089C76C __asm__("rdata_0089C76C");
extern NFS_COPY_READONLY Rdata_0089C84C rdata_0089C84C __asm__("rdata_0089C84C");
extern NFS_COPY_READONLY Rdata_0089C858 rdata_0089C858 __asm__("rdata_0089C858");
extern NFS_COPY_READONLY Rdata_0089C8E0 rdata_0089C8E0 __asm__("rdata_0089C8E0");
extern NFS_COPY_READONLY Rdata_0089C9A4 rdata_0089C9A4 __asm__("rdata_0089C9A4");
extern NFS_COPY_READONLY Rdata_0089C9EC rdata_0089C9EC __asm__("rdata_0089C9EC");
extern NFS_COPY_READONLY Rdata_0089CA38 rdata_0089CA38 __asm__("rdata_0089CA38");
extern NFS_COPY_READONLY Rdata_0089CA70 rdata_0089CA70 __asm__("rdata_0089CA70");
extern NFS_COPY_READONLY float rdata_0089CA9C __asm__("rdata_0089CA9C");
extern NFS_COPY_READONLY Rdata_0089CAA0 rdata_0089CAA0 __asm__("rdata_0089CAA0");
extern NFS_COPY_READONLY Rdata_0089CBF0 rdata_0089CBF0 __asm__("rdata_0089CBF0");
extern NFS_COPY_READONLY Rdata_0089CC18 rdata_0089CC18 __asm__("rdata_0089CC18");
extern NFS_COPY_READONLY Rdata_0089CC28 rdata_0089CC28 __asm__("rdata_0089CC28");
extern NFS_COPY_READONLY Rdata_0089CC40 rdata_0089CC40 __asm__("rdata_0089CC40");
extern NFS_COPY_READONLY Rdata_0089CC5C rdata_0089CC5C __asm__("rdata_0089CC5C");
extern NFS_COPY_READONLY Rdata_0089CC68 rdata_0089CC68 __asm__("rdata_0089CC68");
extern NFS_COPY_READONLY Rdata_0089CC78 rdata_0089CC78 __asm__("rdata_0089CC78");
extern NFS_COPY_READONLY Rdata_0089CCA0 rdata_0089CCA0 __asm__("rdata_0089CCA0");
extern NFS_COPY_READONLY Rdata_0089CCB8 rdata_0089CCB8 __asm__("rdata_0089CCB8");
extern NFS_COPY_READONLY Rdata_0089CCE0 rdata_0089CCE0 __asm__("rdata_0089CCE0");
extern NFS_COPY_READONLY Rdata_0089CD24 rdata_0089CD24 __asm__("rdata_0089CD24");
extern NFS_COPY_READONLY Rdata_0089CD49 rdata_0089CD49 __asm__("rdata_0089CD49");
extern NFS_COPY_READONLY Rdata_0089CD50 rdata_0089CD50 __asm__("rdata_0089CD50");
extern NFS_COPY_READONLY Rdata_0089CD58 rdata_0089CD58 __asm__("rdata_0089CD58");
extern NFS_COPY_READONLY Rdata_0089CD6C rdata_0089CD6C __asm__("rdata_0089CD6C");
extern NFS_COPY_READONLY Rdata_0089CDC8 rdata_0089CDC8 __asm__("rdata_0089CDC8");
extern NFS_COPY_READONLY Rdata_0089CDE0 rdata_0089CDE0 __asm__("rdata_0089CDE0");
extern NFS_COPY_READONLY Rdata_0089CE1C rdata_0089CE1C __asm__("rdata_0089CE1C");
extern NFS_COPY_READONLY Rdata_0089CE30 rdata_0089CE30 __asm__("rdata_0089CE30");
extern NFS_COPY_READONLY Rdata_0089CE44 rdata_0089CE44 __asm__("rdata_0089CE44");
extern NFS_COPY_READONLY Rdata_0089CE50 rdata_0089CE50 __asm__("rdata_0089CE50");
extern NFS_COPY_READONLY Rdata_0089CE68 rdata_0089CE68 __asm__("rdata_0089CE68");
extern NFS_COPY_READONLY Rdata_0089CE80 rdata_0089CE80 __asm__("rdata_0089CE80");
extern NFS_COPY_READONLY Rdata_0089CE88 rdata_0089CE88 __asm__("rdata_0089CE88");
extern NFS_COPY_READONLY Rdata_0089CEA0 rdata_0089CEA0 __asm__("rdata_0089CEA0");
extern NFS_COPY_READONLY Rdata_0089CEB8 rdata_0089CEB8 __asm__("rdata_0089CEB8");
extern NFS_COPY_READONLY Rdata_0089CED0 rdata_0089CED0 __asm__("rdata_0089CED0");
extern NFS_COPY_READONLY Rdata_0089CEF4 rdata_0089CEF4 __asm__("rdata_0089CEF4");
extern NFS_COPY_READONLY Rdata_0089CF60 rdata_0089CF60 __asm__("rdata_0089CF60");
extern NFS_COPY_READONLY Rdata_0089D204 rdata_0089D204 __asm__("rdata_0089D204");
extern NFS_COPY_READONLY Rdata_0089D250 rdata_0089D250 __asm__("rdata_0089D250");
extern NFS_COPY_READONLY Rdata_0089D260 rdata_0089D260 __asm__("rdata_0089D260");
extern NFS_COPY_READONLY Rdata_0089D26C rdata_0089D26C __asm__("rdata_0089D26C");
extern NFS_COPY_READONLY Rdata_0089D27C rdata_0089D27C __asm__("rdata_0089D27C");
extern NFS_COPY_READONLY Rdata_0089D288 rdata_0089D288 __asm__("rdata_0089D288");
extern NFS_COPY_READONLY Rdata_0089D33C rdata_0089D33C __asm__("rdata_0089D33C");
extern NFS_COPY_READONLY Rdata_0089D344 rdata_0089D344 __asm__("rdata_0089D344");
extern NFS_COPY_READONLY Rdata_0089D368 rdata_0089D368 __asm__("rdata_0089D368");
extern NFS_COPY_READONLY Rdata_0089D370 rdata_0089D370 __asm__("rdata_0089D370");
extern NFS_COPY_READONLY Rdata_0089D384 rdata_0089D384 __asm__("rdata_0089D384");
extern NFS_COPY_READONLY Rdata_0089D398 rdata_0089D398 __asm__("rdata_0089D398");
extern NFS_COPY_READONLY Rdata_0089D3A0 rdata_0089D3A0 __asm__("rdata_0089D3A0");
extern NFS_COPY_READONLY Rdata_0089D3B8 rdata_0089D3B8 __asm__("rdata_0089D3B8");
extern NFS_COPY_READONLY Rdata_0089D3C8 rdata_0089D3C8 __asm__("rdata_0089D3C8");
extern NFS_COPY_READONLY Rdata_0089D3D8 rdata_0089D3D8 __asm__("rdata_0089D3D8");
extern NFS_COPY_READONLY Rdata_0089D3E8 rdata_0089D3E8 __asm__("rdata_0089D3E8");
extern NFS_COPY_READONLY Rdata_0089D3F8 rdata_0089D3F8 __asm__("rdata_0089D3F8");
extern NFS_COPY_READONLY Rdata_0089D408 rdata_0089D408 __asm__("rdata_0089D408");
extern NFS_COPY_READONLY Rdata_0089D464 rdata_0089D464 __asm__("rdata_0089D464");
extern NFS_COPY_READONLY Rdata_0089D470 rdata_0089D470 __asm__("rdata_0089D470");
extern NFS_COPY_READONLY Rdata_0089D47C rdata_0089D47C __asm__("rdata_0089D47C");
extern NFS_COPY_READONLY Rdata_0089D488 rdata_0089D488 __asm__("rdata_0089D488");
extern NFS_COPY_READONLY Rdata_0089D494 rdata_0089D494 __asm__("rdata_0089D494");
extern NFS_COPY_READONLY Rdata_0089D4A0 rdata_0089D4A0 __asm__("rdata_0089D4A0");
extern NFS_COPY_READONLY Rdata_0089D4AC rdata_0089D4AC __asm__("rdata_0089D4AC");
extern NFS_COPY_READONLY Rdata_0089D4CC rdata_0089D4CC __asm__("rdata_0089D4CC");
extern NFS_COPY_READONLY Rdata_0089D4D8 rdata_0089D4D8 __asm__("rdata_0089D4D8");
extern NFS_COPY_READONLY Rdata_0089D4E8 rdata_0089D4E8 __asm__("rdata_0089D4E8");
extern NFS_COPY_READONLY Rdata_0089D4F8 rdata_0089D4F8 __asm__("rdata_0089D4F8");
extern NFS_COPY_READONLY Rdata_0089D510 rdata_0089D510 __asm__("rdata_0089D510");
extern NFS_COPY_READONLY Rdata_0089D520 rdata_0089D520 __asm__("rdata_0089D520");
extern NFS_COPY_READONLY Rdata_0089D534 rdata_0089D534 __asm__("rdata_0089D534");
extern NFS_COPY_READONLY Rdata_0089D544 rdata_0089D544 __asm__("rdata_0089D544");
extern NFS_COPY_READONLY Rdata_0089D568 rdata_0089D568 __asm__("rdata_0089D568");
extern NFS_COPY_READONLY Rdata_0089D584 rdata_0089D584 __asm__("rdata_0089D584");
extern NFS_COPY_READONLY Rdata_0089D6E8 rdata_0089D6E8 __asm__("rdata_0089D6E8");
extern NFS_COPY_READONLY Rdata_0089D6F0 rdata_0089D6F0 __asm__("rdata_0089D6F0");
extern NFS_COPY_READONLY Rdata_0089D70C rdata_0089D70C __asm__("rdata_0089D70C");
extern NFS_COPY_READONLY Rdata_0089D728 rdata_0089D728 __asm__("rdata_0089D728");
extern NFS_COPY_READONLY Rdata_0089D768 rdata_0089D768 __asm__("rdata_0089D768");
extern NFS_COPY_READONLY Rdata_0089D7C4 rdata_0089D7C4 __asm__("rdata_0089D7C4");
extern NFS_COPY_READONLY Rdata_0089D7D0 rdata_0089D7D0 __asm__("rdata_0089D7D0");
extern NFS_COPY_READONLY Rdata_0089D7E4 rdata_0089D7E4 __asm__("rdata_0089D7E4");
extern NFS_COPY_READONLY Rdata_0089D7EC rdata_0089D7EC __asm__("rdata_0089D7EC");
extern NFS_COPY_READONLY Rdata_0089D7FC rdata_0089D7FC __asm__("rdata_0089D7FC");
extern NFS_COPY_READONLY Rdata_0089D80C rdata_0089D80C __asm__("rdata_0089D80C");
extern NFS_COPY_READONLY Rdata_0089D82C rdata_0089D82C __asm__("rdata_0089D82C");
extern NFS_COPY_READONLY Rdata_0089D848 rdata_0089D848 __asm__("rdata_0089D848");
extern NFS_COPY_READONLY Rdata_0089D864 rdata_0089D864 __asm__("rdata_0089D864");
extern NFS_COPY_READONLY Rdata_0089D880 rdata_0089D880 __asm__("rdata_0089D880");
extern NFS_COPY_READONLY Rdata_0089D890 rdata_0089D890 __asm__("rdata_0089D890");
extern NFS_COPY_READONLY Rdata_0089D89C rdata_0089D89C __asm__("rdata_0089D89C");
extern NFS_COPY_READONLY Rdata_0089D8A4 rdata_0089D8A4 __asm__("rdata_0089D8A4");
extern NFS_COPY_READONLY Rdata_0089D8B0 rdata_0089D8B0 __asm__("rdata_0089D8B0");
extern NFS_COPY_READONLY Rdata_0089D8C0 rdata_0089D8C0 __asm__("rdata_0089D8C0");
extern NFS_COPY_READONLY Rdata_0089D8E8 rdata_0089D8E8 __asm__("rdata_0089D8E8");
extern NFS_COPY_READONLY Rdata_0089D8F8 rdata_0089D8F8 __asm__("rdata_0089D8F8");
extern NFS_COPY_READONLY Rdata_0089D924 rdata_0089D924 __asm__("rdata_0089D924");
extern NFS_COPY_READONLY Rdata_0089D938 rdata_0089D938 __asm__("rdata_0089D938");
extern NFS_COPY_READONLY Rdata_0089D94C rdata_0089D94C __asm__("rdata_0089D94C");
extern NFS_COPY_READONLY Rdata_0089D960 rdata_0089D960 __asm__("rdata_0089D960");
extern NFS_COPY_READONLY Rdata_0089D970 rdata_0089D970 __asm__("rdata_0089D970");
extern NFS_COPY_READONLY Rdata_0089D984 rdata_0089D984 __asm__("rdata_0089D984");
extern NFS_COPY_READONLY Rdata_0089D9A8 rdata_0089D9A8 __asm__("rdata_0089D9A8");
extern NFS_COPY_READONLY Rdata_0089D9BC rdata_0089D9BC __asm__("rdata_0089D9BC");
extern NFS_COPY_READONLY Rdata_0089DA14 rdata_0089DA14 __asm__("rdata_0089DA14");
extern NFS_COPY_READONLY Rdata_0089DA20 rdata_0089DA20 __asm__("rdata_0089DA20");
extern NFS_COPY_READONLY Rdata_0089DA2C rdata_0089DA2C __asm__("rdata_0089DA2C");
extern NFS_COPY_READONLY Rdata_0089DA38 rdata_0089DA38 __asm__("rdata_0089DA38");
extern NFS_COPY_READONLY Rdata_0089DA50 rdata_0089DA50 __asm__("rdata_0089DA50");
extern NFS_COPY_READONLY Rdata_0089DA84 rdata_0089DA84 __asm__("rdata_0089DA84");
extern NFS_COPY_READONLY Rdata_0089DA8C rdata_0089DA8C __asm__("rdata_0089DA8C");
extern NFS_COPY_READONLY Rdata_0089DAA8 rdata_0089DAA8 __asm__("rdata_0089DAA8");
extern NFS_COPY_READONLY Rdata_0089DAC4 rdata_0089DAC4 __asm__("rdata_0089DAC4");
extern NFS_COPY_READONLY Rdata_0089DAE0 rdata_0089DAE0 __asm__("rdata_0089DAE0");
extern NFS_COPY_READONLY Rdata_0089DAF8 rdata_0089DAF8 __asm__("rdata_0089DAF8");
extern NFS_COPY_READONLY Rdata_0089DB0C rdata_0089DB0C __asm__("rdata_0089DB0C");
extern NFS_COPY_READONLY Rdata_0089DB18 rdata_0089DB18 __asm__("rdata_0089DB18");
extern NFS_COPY_READONLY Rdata_0089DB24 rdata_0089DB24 __asm__("rdata_0089DB24");
extern NFS_COPY_READONLY Rdata_0089DB38 rdata_0089DB38 __asm__("rdata_0089DB38");
extern NFS_COPY_READONLY Rdata_0089DB84 rdata_0089DB84 __asm__("rdata_0089DB84");
extern NFS_COPY_READONLY Rdata_0089DBA0 rdata_0089DBA0 __asm__("rdata_0089DBA0");
extern NFS_COPY_READONLY Rdata_0089DBB0 rdata_0089DBB0 __asm__("rdata_0089DBB0");
extern NFS_COPY_READONLY Rdata_0089DBC8 rdata_0089DBC8 __asm__("rdata_0089DBC8");
extern NFS_COPY_READONLY Rdata_0089DBD8 rdata_0089DBD8 __asm__("rdata_0089DBD8");
extern NFS_COPY_READONLY Rdata_0089DBE8 rdata_0089DBE8 __asm__("rdata_0089DBE8");
extern NFS_COPY_READONLY Rdata_0089DC0C rdata_0089DC0C __asm__("rdata_0089DC0C");
extern NFS_COPY_READONLY Rdata_0089DC18 rdata_0089DC18 __asm__("rdata_0089DC18");
extern NFS_COPY_READONLY Rdata_0089DC34 rdata_0089DC34 __asm__("rdata_0089DC34");
extern NFS_COPY_READONLY Rdata_0089DC44 rdata_0089DC44 __asm__("rdata_0089DC44");
extern NFS_COPY_READONLY Rdata_0089DC58 rdata_0089DC58 __asm__("rdata_0089DC58");
extern NFS_COPY_READONLY Rdata_0089DC98 rdata_0089DC98 __asm__("rdata_0089DC98");
extern NFS_COPY_READONLY Rdata_0089DCAC rdata_0089DCAC __asm__("rdata_0089DCAC");
extern NFS_COPY_READONLY Rdata_0089DCBC rdata_0089DCBC __asm__("rdata_0089DCBC");
extern NFS_COPY_READONLY Rdata_0089DCD4 rdata_0089DCD4 __asm__("rdata_0089DCD4");
extern NFS_COPY_READONLY Rdata_0089DCE8 rdata_0089DCE8 __asm__("rdata_0089DCE8");
extern NFS_COPY_READONLY Rdata_0089DD1C rdata_0089DD1C __asm__("rdata_0089DD1C");
extern NFS_COPY_READONLY Rdata_0089DD30 rdata_0089DD30 __asm__("rdata_0089DD30");
extern NFS_COPY_READONLY Rdata_0089DD40 rdata_0089DD40 __asm__("rdata_0089DD40");
extern NFS_COPY_READONLY Rdata_0089DD50 rdata_0089DD50 __asm__("rdata_0089DD50");
extern NFS_COPY_READONLY Rdata_0089DD60 rdata_0089DD60 __asm__("rdata_0089DD60");
extern NFS_COPY_READONLY Rdata_0089DD6C rdata_0089DD6C __asm__("rdata_0089DD6C");
extern NFS_COPY_READONLY Rdata_0089DDA4 rdata_0089DDA4 __asm__("rdata_0089DDA4");
extern NFS_COPY_READONLY Rdata_0089DDB4 rdata_0089DDB4 __asm__("rdata_0089DDB4");
extern NFS_COPY_READONLY Rdata_0089DDCC rdata_0089DDCC __asm__("rdata_0089DDCC");
extern NFS_COPY_READONLY Rdata_0089DDF4 rdata_0089DDF4 __asm__("rdata_0089DDF4");
extern NFS_COPY_READONLY Rdata_0089DE08 rdata_0089DE08 __asm__("rdata_0089DE08");
extern NFS_COPY_READONLY Rdata_0089DE18 rdata_0089DE18 __asm__("rdata_0089DE18");
extern NFS_COPY_READONLY Rdata_0089DEB8 rdata_0089DEB8 __asm__("rdata_0089DEB8");
extern NFS_COPY_READONLY Rdata_0089DEC8 rdata_0089DEC8 __asm__("rdata_0089DEC8");
extern NFS_COPY_READONLY Rdata_0089DED4 rdata_0089DED4 __asm__("rdata_0089DED4");
extern NFS_COPY_READONLY Rdata_0089DEEC rdata_0089DEEC __asm__("rdata_0089DEEC");
extern NFS_COPY_READONLY Rdata_0089DF90 rdata_0089DF90 __asm__("rdata_0089DF90");
extern NFS_COPY_READONLY uint32_t rdata_0089DFA0 __asm__("rdata_0089DFA0");
extern NFS_COPY_READONLY Rdata_0089DFA4 rdata_0089DFA4 __asm__("rdata_0089DFA4");
extern NFS_COPY_READONLY Rdata_0089DFB0 rdata_0089DFB0 __asm__("rdata_0089DFB0");
extern NFS_COPY_READONLY Rdata_0089DFBC rdata_0089DFBC __asm__("rdata_0089DFBC");
extern NFS_COPY_READONLY Rdata_0089DFD0 rdata_0089DFD0 __asm__("rdata_0089DFD0");
extern NFS_COPY_READONLY Rdata_0089DFDC rdata_0089DFDC __asm__("rdata_0089DFDC");
extern NFS_COPY_READONLY Rdata_0089DFE4 rdata_0089DFE4 __asm__("rdata_0089DFE4");
extern NFS_COPY_READONLY Rdata_0089DFF8 rdata_0089DFF8 __asm__("rdata_0089DFF8");
extern NFS_COPY_READONLY Rdata_0089E008 rdata_0089E008 __asm__("rdata_0089E008");
extern NFS_COPY_READONLY Rdata_0089E024 rdata_0089E024 __asm__("rdata_0089E024");
extern NFS_COPY_READONLY Rdata_0089E084 rdata_0089E084 __asm__("rdata_0089E084");
extern NFS_COPY_READONLY Rdata_0089E08C rdata_0089E08C __asm__("rdata_0089E08C");
extern NFS_COPY_READONLY Rdata_0089E098 rdata_0089E098 __asm__("rdata_0089E098");
extern NFS_COPY_READONLY Rdata_0089E0A4 rdata_0089E0A4 __asm__("rdata_0089E0A4");
extern NFS_COPY_READONLY Rdata_0089E0B0 rdata_0089E0B0 __asm__("rdata_0089E0B0");
extern NFS_COPY_READONLY Rdata_0089E0B8 rdata_0089E0B8 __asm__("rdata_0089E0B8");
extern NFS_COPY_READONLY Rdata_0089E0C4 rdata_0089E0C4 __asm__("rdata_0089E0C4");
extern NFS_COPY_READONLY Rdata_0089E134 rdata_0089E134 __asm__("rdata_0089E134");
extern NFS_COPY_READONLY Rdata_0089E158 rdata_0089E158 __asm__("rdata_0089E158");
extern NFS_COPY_READONLY Rdata_0089E16C rdata_0089E16C __asm__("rdata_0089E16C");
extern NFS_COPY_READONLY Rdata_0089E194 rdata_0089E194 __asm__("rdata_0089E194");
extern NFS_COPY_READONLY Rdata_0089E1A4 rdata_0089E1A4 __asm__("rdata_0089E1A4");
extern NFS_COPY_READONLY Rdata_0089E1B0 rdata_0089E1B0 __asm__("rdata_0089E1B0");
extern NFS_COPY_READONLY Rdata_0089E1C4 rdata_0089E1C4 __asm__("rdata_0089E1C4");
extern NFS_COPY_READONLY Rdata_0089E1D4 rdata_0089E1D4 __asm__("rdata_0089E1D4");
extern NFS_COPY_READONLY Rdata_0089E1E8 rdata_0089E1E8 __asm__("rdata_0089E1E8");
extern NFS_COPY_READONLY Rdata_0089E1F4 rdata_0089E1F4 __asm__("rdata_0089E1F4");
extern NFS_COPY_READONLY Rdata_0089E1FC rdata_0089E1FC __asm__("rdata_0089E1FC");
extern NFS_COPY_READONLY Rdata_0089E20C rdata_0089E20C __asm__("rdata_0089E20C");
extern NFS_COPY_READONLY Rdata_0089E21C rdata_0089E21C __asm__("rdata_0089E21C");
extern NFS_COPY_READONLY Rdata_0089E234 rdata_0089E234 __asm__("rdata_0089E234");
extern NFS_COPY_READONLY Rdata_0089E244 rdata_0089E244 __asm__("rdata_0089E244");
extern NFS_COPY_READONLY Rdata_0089E258 rdata_0089E258 __asm__("rdata_0089E258");
extern NFS_COPY_READONLY Rdata_0089E27C rdata_0089E27C __asm__("rdata_0089E27C");
extern NFS_COPY_READONLY Rdata_0089E284 rdata_0089E284 __asm__("rdata_0089E284");
extern NFS_COPY_READONLY Rdata_0089E29C rdata_0089E29C __asm__("rdata_0089E29C");
extern NFS_COPY_READONLY Rdata_0089E2AC rdata_0089E2AC __asm__("rdata_0089E2AC");
extern NFS_COPY_READONLY Rdata_0089E2E8 rdata_0089E2E8 __asm__("rdata_0089E2E8");
extern NFS_COPY_READONLY Rdata_0089E2F8 rdata_0089E2F8 __asm__("rdata_0089E2F8");
extern NFS_COPY_READONLY Rdata_0089E308 rdata_0089E308 __asm__("rdata_0089E308");
extern NFS_COPY_READONLY Rdata_0089E318 rdata_0089E318 __asm__("rdata_0089E318");
extern NFS_COPY_READONLY Rdata_0089E328 rdata_0089E328 __asm__("rdata_0089E328");
extern NFS_COPY_READONLY Rdata_0089E338 rdata_0089E338 __asm__("rdata_0089E338");
extern NFS_COPY_READONLY Rdata_0089E348 rdata_0089E348 __asm__("rdata_0089E348");
extern NFS_COPY_READONLY Rdata_0089E358 rdata_0089E358 __asm__("rdata_0089E358");
extern NFS_COPY_READONLY Rdata_0089E360 rdata_0089E360 __asm__("rdata_0089E360");
extern NFS_COPY_READONLY Rdata_0089E36C rdata_0089E36C __asm__("rdata_0089E36C");
extern NFS_COPY_READONLY Rdata_0089E378 rdata_0089E378 __asm__("rdata_0089E378");
extern NFS_COPY_READONLY Rdata_0089E384 rdata_0089E384 __asm__("rdata_0089E384");
extern NFS_COPY_READONLY Rdata_0089E398 rdata_0089E398 __asm__("rdata_0089E398");
extern NFS_COPY_READONLY Rdata_0089E3C4 rdata_0089E3C4 __asm__("rdata_0089E3C4");
extern NFS_COPY_READONLY Rdata_0089E3DC rdata_0089E3DC __asm__("rdata_0089E3DC");
extern NFS_COPY_READONLY uint32_t rdata_0089E3E8 __asm__("rdata_0089E3E8");
extern NFS_COPY_READONLY uint32_t rdata_0089E3EC __asm__("rdata_0089E3EC");
extern NFS_COPY_READONLY Rdata_0089E418 rdata_0089E418 __asm__("rdata_0089E418");
extern NFS_COPY_READONLY Rdata_0089E43C rdata_0089E43C __asm__("rdata_0089E43C");
extern NFS_COPY_READONLY Rdata_0089E444 rdata_0089E444 __asm__("rdata_0089E444");
extern NFS_COPY_READONLY Rdata_0089E44C rdata_0089E44C __asm__("rdata_0089E44C");
extern NFS_COPY_READONLY Rdata_0089E458 rdata_0089E458 __asm__("rdata_0089E458");
extern NFS_COPY_READONLY Rdata_0089E464 rdata_0089E464 __asm__("rdata_0089E464");
extern NFS_COPY_READONLY Rdata_0089E46C rdata_0089E46C __asm__("rdata_0089E46C");
extern NFS_COPY_READONLY Rdata_0089E474 rdata_0089E474 __asm__("rdata_0089E474");
extern NFS_COPY_READONLY Rdata_0089E490 rdata_0089E490 __asm__("rdata_0089E490");
extern NFS_COPY_READONLY Rdata_0089E4AC rdata_0089E4AC __asm__("rdata_0089E4AC");
extern NFS_COPY_READONLY Rdata_0089E52C rdata_0089E52C __asm__("rdata_0089E52C");
extern NFS_COPY_READONLY Rdata_0089E540 rdata_0089E540 __asm__("rdata_0089E540");
extern NFS_COPY_READONLY Rdata_0089E55C rdata_0089E55C __asm__("rdata_0089E55C");
extern NFS_COPY_READONLY Rdata_0089E568 rdata_0089E568 __asm__("rdata_0089E568");
extern NFS_COPY_READONLY Rdata_0089E580 rdata_0089E580 __asm__("rdata_0089E580");
extern NFS_COPY_READONLY Rdata_0089E58C rdata_0089E58C __asm__("rdata_0089E58C");
extern NFS_COPY_READONLY Rdata_0089E5F0 rdata_0089E5F0 __asm__("rdata_0089E5F0");
extern NFS_COPY_READONLY Rdata_0089E600 rdata_0089E600 __asm__("rdata_0089E600");
extern NFS_COPY_READONLY Rdata_0089E610 rdata_0089E610 __asm__("rdata_0089E610");
extern NFS_COPY_READONLY Rdata_0089E624 rdata_0089E624 __asm__("rdata_0089E624");
extern NFS_COPY_READONLY Rdata_0089E650 rdata_0089E650 __asm__("rdata_0089E650");
extern NFS_COPY_READONLY Rdata_0089E6C0 rdata_0089E6C0 __asm__("rdata_0089E6C0");
extern NFS_COPY_READONLY Rdata_0089E6C8 rdata_0089E6C8 __asm__("rdata_0089E6C8");
extern NFS_COPY_READONLY Rdata_0089E6D4 rdata_0089E6D4 __asm__("rdata_0089E6D4");
extern NFS_COPY_READONLY Rdata_0089E6E4 rdata_0089E6E4 __asm__("rdata_0089E6E4");
extern NFS_COPY_READONLY Rdata_0089E710 rdata_0089E710 __asm__("rdata_0089E710");
extern NFS_COPY_READONLY Rdata_0089E71C rdata_0089E71C __asm__("rdata_0089E71C");
extern NFS_COPY_READONLY Rdata_0089E724 rdata_0089E724 __asm__("rdata_0089E724");
extern NFS_COPY_READONLY Rdata_0089E730 rdata_0089E730 __asm__("rdata_0089E730");
extern NFS_COPY_READONLY Rdata_0089E740 rdata_0089E740 __asm__("rdata_0089E740");
extern NFS_COPY_READONLY Rdata_0089E790 rdata_0089E790 __asm__("rdata_0089E790");
extern NFS_COPY_READONLY Rdata_0089E7A0 rdata_0089E7A0 __asm__("rdata_0089E7A0");
extern NFS_COPY_READONLY Rdata_0089E7C8 rdata_0089E7C8 __asm__("rdata_0089E7C8");
extern NFS_COPY_READONLY Rdata_0089E7EC rdata_0089E7EC __asm__("rdata_0089E7EC");
extern NFS_COPY_READONLY Rdata_0089E868 rdata_0089E868 __asm__("rdata_0089E868");
extern NFS_COPY_READONLY Rdata_0089E898 rdata_0089E898 __asm__("rdata_0089E898");
extern NFS_COPY_READONLY Rdata_0089E8AC rdata_0089E8AC __asm__("rdata_0089E8AC");
extern NFS_COPY_READONLY Rdata_0089E8B8 rdata_0089E8B8 __asm__("rdata_0089E8B8");
extern NFS_COPY_READONLY Rdata_0089E8E4 rdata_0089E8E4 __asm__("rdata_0089E8E4");
extern NFS_COPY_READONLY Rdata_0089E914 rdata_0089E914 __asm__("rdata_0089E914");
extern NFS_COPY_READONLY Rdata_0089E930 rdata_0089E930 __asm__("rdata_0089E930");
extern NFS_COPY_READONLY Rdata_0089E940 rdata_0089E940 __asm__("rdata_0089E940");
extern NFS_COPY_READONLY Rdata_0089E954 rdata_0089E954 __asm__("rdata_0089E954");
extern NFS_COPY_READONLY Rdata_0089E960 rdata_0089E960 __asm__("rdata_0089E960");
extern NFS_COPY_READONLY Rdata_0089E96C rdata_0089E96C __asm__("rdata_0089E96C");
extern NFS_COPY_READONLY Rdata_0089E978 rdata_0089E978 __asm__("rdata_0089E978");
extern NFS_COPY_READONLY Rdata_0089E980 rdata_0089E980 __asm__("rdata_0089E980");
extern NFS_COPY_READONLY Rdata_0089E9A0 rdata_0089E9A0 __asm__("rdata_0089E9A0");
extern NFS_COPY_READONLY Rdata_0089EA18 rdata_0089EA18 __asm__("rdata_0089EA18");
extern NFS_COPY_READONLY Rdata_0089EA20 rdata_0089EA20 __asm__("rdata_0089EA20");
extern NFS_COPY_READONLY Rdata_0089EA34 rdata_0089EA34 __asm__("rdata_0089EA34");
extern NFS_COPY_READONLY Rdata_0089EA44 rdata_0089EA44 __asm__("rdata_0089EA44");
extern NFS_COPY_READONLY Rdata_0089EA58 rdata_0089EA58 __asm__("rdata_0089EA58");
extern NFS_COPY_READONLY Rdata_0089EA70 rdata_0089EA70 __asm__("rdata_0089EA70");
extern NFS_COPY_READONLY Rdata_0089EA94 rdata_0089EA94 __asm__("rdata_0089EA94");
extern NFS_COPY_READONLY Rdata_0089EAD4 rdata_0089EAD4 __asm__("rdata_0089EAD4");
extern NFS_COPY_READONLY Rdata_0089EAE8 rdata_0089EAE8 __asm__("rdata_0089EAE8");
extern NFS_COPY_READONLY Rdata_0089EB04 rdata_0089EB04 __asm__("rdata_0089EB04");
extern NFS_COPY_READONLY Rdata_0089EB30 rdata_0089EB30 __asm__("rdata_0089EB30");
extern NFS_COPY_READONLY Rdata_0089EB50 rdata_0089EB50 __asm__("rdata_0089EB50");
extern NFS_COPY_READONLY Rdata_0089EB68 rdata_0089EB68 __asm__("rdata_0089EB68");
extern NFS_COPY_READONLY NfsDouble rdata_0089EB80 __asm__("rdata_0089EB80");
extern NFS_COPY_READONLY NfsDouble rdata_0089EB90 __asm__("rdata_0089EB90");
extern NFS_COPY_READONLY NfsDouble rdata_0089EB98 __asm__("rdata_0089EB98");
extern NFS_COPY_READONLY Rdata_0089EBA0 rdata_0089EBA0 __asm__("rdata_0089EBA0");
extern NFS_COPY_READONLY Rdata_0089EBB8 rdata_0089EBB8 __asm__("rdata_0089EBB8");
extern NFS_COPY_READONLY Rdata_0089EBC0 rdata_0089EBC0 __asm__("rdata_0089EBC0");
extern NFS_COPY_READONLY Rdata_0089EBEC rdata_0089EBEC __asm__("rdata_0089EBEC");
extern NFS_COPY_READONLY Rdata_0089EC24 rdata_0089EC24 __asm__("rdata_0089EC24");
extern NFS_COPY_READONLY Rdata_0089EC4C rdata_0089EC4C __asm__("rdata_0089EC4C");
extern NFS_COPY_READONLY Rdata_0089EC54 rdata_0089EC54 __asm__("rdata_0089EC54");
extern NFS_COPY_READONLY Rdata_0089EC68 rdata_0089EC68 __asm__("rdata_0089EC68");
extern NFS_COPY_READONLY Rdata_0089EC98 rdata_0089EC98 __asm__("rdata_0089EC98");
extern NFS_COPY_READONLY Rdata_0089ECAC rdata_0089ECAC __asm__("rdata_0089ECAC");
extern NFS_COPY_READONLY Rdata_0089ECDC rdata_0089ECDC __asm__("rdata_0089ECDC");
extern NFS_COPY_READONLY Rdata_0089ECE8 rdata_0089ECE8 __asm__("rdata_0089ECE8");
extern NFS_COPY_READONLY Rdata_0089ED50 rdata_0089ED50 __asm__("rdata_0089ED50");
extern NFS_COPY_READONLY Rdata_0089ED8C rdata_0089ED8C __asm__("rdata_0089ED8C");
extern NFS_COPY_READONLY Rdata_0089EDD0 rdata_0089EDD0 __asm__("rdata_0089EDD0");
extern NFS_COPY_READONLY Rdata_0089EDEC rdata_0089EDEC __asm__("rdata_0089EDEC");
extern NFS_COPY_READONLY Rdata_0089EE00 rdata_0089EE00 __asm__("rdata_0089EE00");
extern NFS_COPY_READONLY Rdata_0089EE14 rdata_0089EE14 __asm__("rdata_0089EE14");
extern NFS_COPY_READONLY Rdata_0089EE24 rdata_0089EE24 __asm__("rdata_0089EE24");
extern NFS_COPY_READONLY Rdata_0089EE38 rdata_0089EE38 __asm__("rdata_0089EE38");
extern NFS_COPY_READONLY Rdata_0089EE4C rdata_0089EE4C __asm__("rdata_0089EE4C");
extern NFS_COPY_READONLY Rdata_0089EE60 rdata_0089EE60 __asm__("rdata_0089EE60");
extern NFS_COPY_READONLY Rdata_0089EE78 rdata_0089EE78 __asm__("rdata_0089EE78");
extern NFS_COPY_READONLY Rdata_0089EE90 rdata_0089EE90 __asm__("rdata_0089EE90");
extern NFS_COPY_READONLY Rdata_0089EED0 rdata_0089EED0 __asm__("rdata_0089EED0");
extern NFS_COPY_READONLY Rdata_0089EF34 rdata_0089EF34 __asm__("rdata_0089EF34");
extern NFS_COPY_READONLY Rdata_0089EF48 rdata_0089EF48 __asm__("rdata_0089EF48");
extern NFS_COPY_READONLY Rdata_0089EF64 rdata_0089EF64 __asm__("rdata_0089EF64");
extern NFS_COPY_READONLY Rdata_0089EF80 rdata_0089EF80 __asm__("rdata_0089EF80");
extern NFS_COPY_READONLY Rdata_0089EF98 rdata_0089EF98 __asm__("rdata_0089EF98");
extern NFS_COPY_READONLY Rdata_0089EFAC rdata_0089EFAC __asm__("rdata_0089EFAC");
extern NFS_COPY_READONLY Rdata_0089EFC0 rdata_0089EFC0 __asm__("rdata_0089EFC0");
extern NFS_COPY_READONLY uint32_t rdata_0089EFD4 __asm__("rdata_0089EFD4");
extern NFS_COPY_READONLY uint32_t rdata_0089EFD8 __asm__("rdata_0089EFD8");
extern NFS_COPY_READONLY Rdata_0089F008 rdata_0089F008 __asm__("rdata_0089F008");
extern NFS_COPY_READONLY Rdata_0089F044 rdata_0089F044 __asm__("rdata_0089F044");
extern NFS_COPY_READONLY Rdata_0089F054 rdata_0089F054 __asm__("rdata_0089F054");
extern NFS_COPY_READONLY Rdata_0089F064 rdata_0089F064 __asm__("rdata_0089F064");
extern NFS_COPY_READONLY Rdata_0089F098 rdata_0089F098 __asm__("rdata_0089F098");
extern NFS_COPY_READONLY Rdata_0089F0B4 rdata_0089F0B4 __asm__("rdata_0089F0B4");
extern NFS_COPY_READONLY Rdata_0089F0D0 rdata_0089F0D0 __asm__("rdata_0089F0D0");
extern NFS_COPY_READONLY Rdata_0089F0EC rdata_0089F0EC __asm__("rdata_0089F0EC");
extern NFS_COPY_READONLY Rdata_0089F108 rdata_0089F108 __asm__("rdata_0089F108");
extern NFS_COPY_READONLY Rdata_0089F124 rdata_0089F124 __asm__("rdata_0089F124");
extern NFS_COPY_READONLY Rdata_0089F170 rdata_0089F170 __asm__("rdata_0089F170");
extern NFS_COPY_READONLY Rdata_0089F198 rdata_0089F198 __asm__("rdata_0089F198");
extern NFS_COPY_READONLY Rdata_0089F1B4 rdata_0089F1B4 __asm__("rdata_0089F1B4");
extern NFS_COPY_READONLY float rdata_0089F248 __asm__("rdata_0089F248");
extern NFS_COPY_READONLY float rdata_0089F24C __asm__("rdata_0089F24C");
extern NFS_COPY_READONLY float rdata_0089F254 __asm__("rdata_0089F254");
extern NFS_COPY_READONLY float rdata_0089F258 __asm__("rdata_0089F258");
extern NFS_COPY_READONLY float rdata_0089F25C __asm__("rdata_0089F25C");
extern NFS_COPY_READONLY float rdata_0089F260 __asm__("rdata_0089F260");
extern NFS_COPY_READONLY Rdata_0089F264 rdata_0089F264 __asm__("rdata_0089F264");
extern NFS_COPY_READONLY Rdata_0089F274 rdata_0089F274 __asm__("rdata_0089F274");
extern NFS_COPY_READONLY Rdata_0089F298 rdata_0089F298 __asm__("rdata_0089F298");
extern NFS_COPY_READONLY float rdata_0089F3C0 __asm__("rdata_0089F3C0");
extern NFS_COPY_READONLY Rdata_0089F3C4 rdata_0089F3C4 __asm__("rdata_0089F3C4");
extern NFS_COPY_READONLY Rdata_0089F71C rdata_0089F71C __asm__("rdata_0089F71C");
extern NFS_COPY_READONLY Rdata_0089F730 rdata_0089F730 __asm__("rdata_0089F730");
extern NFS_COPY_READONLY Rdata_0089F744 rdata_0089F744 __asm__("rdata_0089F744");
extern NFS_COPY_READONLY Rdata_0089F75C rdata_0089F75C __asm__("rdata_0089F75C");
extern NFS_COPY_READONLY Rdata_0089F774 rdata_0089F774 __asm__("rdata_0089F774");
extern NFS_COPY_READONLY Rdata_0089F794 rdata_0089F794 __asm__("rdata_0089F794");
extern NFS_COPY_READONLY Rdata_0089F7B4 rdata_0089F7B4 __asm__("rdata_0089F7B4");
extern NFS_COPY_READONLY Rdata_0089F7C4 rdata_0089F7C4 __asm__("rdata_0089F7C4");
extern NFS_COPY_READONLY Rdata_0089F7DC rdata_0089F7DC __asm__("rdata_0089F7DC");
extern NFS_COPY_READONLY Rdata_0089F7EC rdata_0089F7EC __asm__("rdata_0089F7EC");
extern NFS_COPY_READONLY Rdata_0089F814 rdata_0089F814 __asm__("rdata_0089F814");
extern NFS_COPY_READONLY Rdata_0089F828 rdata_0089F828 __asm__("rdata_0089F828");
extern NFS_COPY_READONLY Rdata_0089F83C rdata_0089F83C __asm__("rdata_0089F83C");
extern NFS_COPY_READONLY Rdata_0089F84C rdata_0089F84C __asm__("rdata_0089F84C");
extern NFS_COPY_READONLY Rdata_0089F85C rdata_0089F85C __asm__("rdata_0089F85C");
extern NFS_COPY_READONLY Rdata_0089F86C rdata_0089F86C __asm__("rdata_0089F86C");
extern NFS_COPY_READONLY Rdata_0089F87C rdata_0089F87C __asm__("rdata_0089F87C");
extern NFS_COPY_READONLY Rdata_0089F89C rdata_0089F89C __asm__("rdata_0089F89C");
extern NFS_COPY_READONLY Rdata_0089F8AC rdata_0089F8AC __asm__("rdata_0089F8AC");
extern NFS_COPY_READONLY Rdata_0089F8D0 rdata_0089F8D0 __asm__("rdata_0089F8D0");
extern NFS_COPY_READONLY Rdata_0089F8EC rdata_0089F8EC __asm__("rdata_0089F8EC");
extern NFS_COPY_READONLY Rdata_0089F904 rdata_0089F904 __asm__("rdata_0089F904");
extern NFS_COPY_READONLY Rdata_0089F914 rdata_0089F914 __asm__("rdata_0089F914");
extern NFS_COPY_READONLY Rdata_0089F928 rdata_0089F928 __asm__("rdata_0089F928");
extern NFS_COPY_READONLY Rdata_0089F934 rdata_0089F934 __asm__("rdata_0089F934");
extern NFS_COPY_READONLY Rdata_0089F948 rdata_0089F948 __asm__("rdata_0089F948");
extern NFS_COPY_READONLY Rdata_0089F954 rdata_0089F954 __asm__("rdata_0089F954");
extern NFS_COPY_READONLY Rdata_0089F960 rdata_0089F960 __asm__("rdata_0089F960");
extern NFS_COPY_READONLY Rdata_0089F974 rdata_0089F974 __asm__("rdata_0089F974");
extern NFS_COPY_READONLY Rdata_0089F980 rdata_0089F980 __asm__("rdata_0089F980");
extern NFS_COPY_READONLY Rdata_0089F99C rdata_0089F99C __asm__("rdata_0089F99C");
extern NFS_COPY_READONLY Rdata_0089F9B0 rdata_0089F9B0 __asm__("rdata_0089F9B0");
extern NFS_COPY_READONLY Rdata_0089F9C8 rdata_0089F9C8 __asm__("rdata_0089F9C8");
extern NFS_COPY_READONLY Rdata_0089F9D8 rdata_0089F9D8 __asm__("rdata_0089F9D8");
extern NFS_COPY_READONLY Rdata_0089F9F4 rdata_0089F9F4 __asm__("rdata_0089F9F4");
extern NFS_COPY_READONLY Rdata_0089FA08 rdata_0089FA08 __asm__("rdata_0089FA08");
extern NFS_COPY_READONLY Rdata_0089FA24 rdata_0089FA24 __asm__("rdata_0089FA24");
extern NFS_COPY_READONLY Rdata_0089FA38 rdata_0089FA38 __asm__("rdata_0089FA38");
extern NFS_COPY_READONLY Rdata_0089FA4C rdata_0089FA4C __asm__("rdata_0089FA4C");
extern NFS_COPY_READONLY Rdata_0089FA70 rdata_0089FA70 __asm__("rdata_0089FA70");
extern NFS_COPY_READONLY Rdata_0089FA88 rdata_0089FA88 __asm__("rdata_0089FA88");
extern NFS_COPY_READONLY Rdata_0089FAA8 rdata_0089FAA8 __asm__("rdata_0089FAA8");
extern NFS_COPY_READONLY Rdata_0089FAC0 rdata_0089FAC0 __asm__("rdata_0089FAC0");
extern NFS_COPY_READONLY Rdata_0089FAD4 rdata_0089FAD4 __asm__("rdata_0089FAD4");
extern NFS_COPY_READONLY Rdata_0089FAF0 rdata_0089FAF0 __asm__("rdata_0089FAF0");
extern NFS_COPY_READONLY Rdata_0089FAFC rdata_0089FAFC __asm__("rdata_0089FAFC");
extern NFS_COPY_READONLY Rdata_0089FB14 rdata_0089FB14 __asm__("rdata_0089FB14");
extern NFS_COPY_READONLY Rdata_0089FB28 rdata_0089FB28 __asm__("rdata_0089FB28");
extern NFS_COPY_READONLY Rdata_0089FB44 rdata_0089FB44 __asm__("rdata_0089FB44");
extern NFS_COPY_READONLY Rdata_0089FB5C rdata_0089FB5C __asm__("rdata_0089FB5C");
extern NFS_COPY_READONLY Rdata_0089FB74 rdata_0089FB74 __asm__("rdata_0089FB74");
extern NFS_COPY_READONLY Rdata_0089FB90 rdata_0089FB90 __asm__("rdata_0089FB90");
extern NFS_COPY_READONLY Rdata_0089FBAC rdata_0089FBAC __asm__("rdata_0089FBAC");
extern NFS_COPY_READONLY Rdata_0089FBDC rdata_0089FBDC __asm__("rdata_0089FBDC");
extern NFS_COPY_READONLY Rdata_0089FBEC rdata_0089FBEC __asm__("rdata_0089FBEC");
extern NFS_COPY_READONLY Rdata_0089FC14 rdata_0089FC14 __asm__("rdata_0089FC14");
extern NFS_COPY_READONLY Rdata_0089FC24 rdata_0089FC24 __asm__("rdata_0089FC24");
extern NFS_COPY_READONLY Rdata_0089FC38 rdata_0089FC38 __asm__("rdata_0089FC38");
extern NFS_COPY_READONLY Rdata_0089FC4C rdata_0089FC4C __asm__("rdata_0089FC4C");
extern NFS_COPY_READONLY Rdata_0089FC64 rdata_0089FC64 __asm__("rdata_0089FC64");
extern NFS_COPY_READONLY Rdata_0089FC6C rdata_0089FC6C __asm__("rdata_0089FC6C");
extern NFS_COPY_READONLY Rdata_0089FC78 rdata_0089FC78 __asm__("rdata_0089FC78");
extern NFS_COPY_READONLY Rdata_0089FC80 rdata_0089FC80 __asm__("rdata_0089FC80");
extern NFS_COPY_READONLY Rdata_0089FC88 rdata_0089FC88 __asm__("rdata_0089FC88");
extern NFS_COPY_READONLY Rdata_0089FC90 rdata_0089FC90 __asm__("rdata_0089FC90");
extern NFS_COPY_READONLY Rdata_0089FC98 rdata_0089FC98 __asm__("rdata_0089FC98");
extern NFS_COPY_READONLY Rdata_0089FCA0 rdata_0089FCA0 __asm__("rdata_0089FCA0");
extern NFS_COPY_READONLY Rdata_0089FCA8 rdata_0089FCA8 __asm__("rdata_0089FCA8");
extern NFS_COPY_READONLY Rdata_0089FCB0 rdata_0089FCB0 __asm__("rdata_0089FCB0");
extern NFS_COPY_READONLY Rdata_0089FCBC rdata_0089FCBC __asm__("rdata_0089FCBC");
extern NFS_COPY_READONLY Rdata_0089FCC4 rdata_0089FCC4 __asm__("rdata_0089FCC4");
extern NFS_COPY_READONLY Rdata_0089FCCC rdata_0089FCCC __asm__("rdata_0089FCCC");
extern NFS_COPY_READONLY Rdata_0089FCD4 rdata_0089FCD4 __asm__("rdata_0089FCD4");
extern NFS_COPY_READONLY Rdata_0089FCE0 rdata_0089FCE0 __asm__("rdata_0089FCE0");
extern NFS_COPY_READONLY Rdata_0089FCE8 rdata_0089FCE8 __asm__("rdata_0089FCE8");
extern NFS_COPY_READONLY Rdata_0089FCF0 rdata_0089FCF0 __asm__("rdata_0089FCF0");
extern NFS_COPY_READONLY Rdata_0089FCF8 rdata_0089FCF8 __asm__("rdata_0089FCF8");
extern NFS_COPY_READONLY Rdata_0089FD00 rdata_0089FD00 __asm__("rdata_0089FD00");
extern NFS_COPY_READONLY Rdata_0089FD08 rdata_0089FD08 __asm__("rdata_0089FD08");
extern NFS_COPY_READONLY Rdata_0089FD10 rdata_0089FD10 __asm__("rdata_0089FD10");
extern NFS_COPY_READONLY Rdata_0089FD18 rdata_0089FD18 __asm__("rdata_0089FD18");
extern NFS_COPY_READONLY Rdata_0089FD20 rdata_0089FD20 __asm__("rdata_0089FD20");
extern NFS_COPY_READONLY Rdata_0089FD2C rdata_0089FD2C __asm__("rdata_0089FD2C");
extern NFS_COPY_READONLY Rdata_0089FD34 rdata_0089FD34 __asm__("rdata_0089FD34");
extern NFS_COPY_READONLY Rdata_0089FD3C rdata_0089FD3C __asm__("rdata_0089FD3C");
extern NFS_COPY_READONLY Rdata_0089FD44 rdata_0089FD44 __asm__("rdata_0089FD44");
extern NFS_COPY_READONLY Rdata_0089FD4C rdata_0089FD4C __asm__("rdata_0089FD4C");
extern NFS_COPY_READONLY Rdata_0089FD54 rdata_0089FD54 __asm__("rdata_0089FD54");
extern NFS_COPY_READONLY Rdata_0089FD5C rdata_0089FD5C __asm__("rdata_0089FD5C");
extern NFS_COPY_READONLY Rdata_0089FD64 rdata_0089FD64 __asm__("rdata_0089FD64");
extern NFS_COPY_READONLY Rdata_0089FD6C rdata_0089FD6C __asm__("rdata_0089FD6C");
extern NFS_COPY_READONLY Rdata_0089FD74 rdata_0089FD74 __asm__("rdata_0089FD74");
extern NFS_COPY_READONLY Rdata_0089FD7C rdata_0089FD7C __asm__("rdata_0089FD7C");
extern NFS_COPY_READONLY Rdata_0089FD84 rdata_0089FD84 __asm__("rdata_0089FD84");
extern NFS_COPY_READONLY Rdata_0089FD8C rdata_0089FD8C __asm__("rdata_0089FD8C");
extern NFS_COPY_READONLY Rdata_0089FD94 rdata_0089FD94 __asm__("rdata_0089FD94");
extern NFS_COPY_READONLY Rdata_0089FD9C rdata_0089FD9C __asm__("rdata_0089FD9C");
extern NFS_COPY_READONLY Rdata_0089FDA4 rdata_0089FDA4 __asm__("rdata_0089FDA4");
extern NFS_COPY_READONLY Rdata_0089FDAC rdata_0089FDAC __asm__("rdata_0089FDAC");
extern NFS_COPY_READONLY Rdata_0089FDB4 rdata_0089FDB4 __asm__("rdata_0089FDB4");
extern NFS_COPY_READONLY Rdata_0089FDC0 rdata_0089FDC0 __asm__("rdata_0089FDC0");
extern NFS_COPY_READONLY Rdata_0089FDC8 rdata_0089FDC8 __asm__("rdata_0089FDC8");
extern NFS_COPY_READONLY Rdata_0089FDD0 rdata_0089FDD0 __asm__("rdata_0089FDD0");
extern NFS_COPY_READONLY Rdata_0089FDEC rdata_0089FDEC __asm__("rdata_0089FDEC");
extern NFS_COPY_READONLY Rdata_0089FE04 rdata_0089FE04 __asm__("rdata_0089FE04");
extern NFS_COPY_READONLY Rdata_0089FE0C rdata_0089FE0C __asm__("rdata_0089FE0C");
extern NFS_COPY_READONLY Rdata_0089FE24 rdata_0089FE24 __asm__("rdata_0089FE24");
extern NFS_COPY_READONLY Rdata_0089FE2C rdata_0089FE2C __asm__("rdata_0089FE2C");
extern NFS_COPY_READONLY Rdata_0089FE44 rdata_0089FE44 __asm__("rdata_0089FE44");
extern NFS_COPY_READONLY Rdata_0089FE4C rdata_0089FE4C __asm__("rdata_0089FE4C");
extern NFS_COPY_READONLY Rdata_0089FE64 rdata_0089FE64 __asm__("rdata_0089FE64");
extern NFS_COPY_READONLY Rdata_0089FE6C rdata_0089FE6C __asm__("rdata_0089FE6C");
extern NFS_COPY_READONLY Rdata_0089FE80 rdata_0089FE80 __asm__("rdata_0089FE80");
extern NFS_COPY_READONLY Rdata_0089FE88 rdata_0089FE88 __asm__("rdata_0089FE88");
extern NFS_COPY_READONLY Rdata_0089FEA0 rdata_0089FEA0 __asm__("rdata_0089FEA0");
extern NFS_COPY_READONLY Rdata_0089FEA8 rdata_0089FEA8 __asm__("rdata_0089FEA8");
extern NFS_COPY_READONLY Rdata_0089FEC0 rdata_0089FEC0 __asm__("rdata_0089FEC0");
extern NFS_COPY_READONLY Rdata_0089FEC8 rdata_0089FEC8 __asm__("rdata_0089FEC8");
extern NFS_COPY_READONLY Rdata_0089FEE0 rdata_0089FEE0 __asm__("rdata_0089FEE0");
extern NFS_COPY_READONLY Rdata_0089FEF8 rdata_0089FEF8 __asm__("rdata_0089FEF8");
extern NFS_COPY_READONLY Rdata_0089FF00 rdata_0089FF00 __asm__("rdata_0089FF00");
extern NFS_COPY_READONLY Rdata_0089FF18 rdata_0089FF18 __asm__("rdata_0089FF18");
extern NFS_COPY_READONLY Rdata_0089FF20 rdata_0089FF20 __asm__("rdata_0089FF20");
extern NFS_COPY_READONLY Rdata_0089FF40 rdata_0089FF40 __asm__("rdata_0089FF40");
extern NFS_COPY_READONLY Rdata_0089FF50 rdata_0089FF50 __asm__("rdata_0089FF50");
extern NFS_COPY_READONLY Rdata_0089FF60 rdata_0089FF60 __asm__("rdata_0089FF60");
extern NFS_COPY_READONLY Rdata_0089FF78 rdata_0089FF78 __asm__("rdata_0089FF78");
extern NFS_COPY_READONLY Rdata_0089FF84 rdata_0089FF84 __asm__("rdata_0089FF84");
extern NFS_COPY_READONLY Rdata_0089FF94 rdata_0089FF94 __asm__("rdata_0089FF94");
extern NFS_COPY_READONLY Rdata_0089FFA8 rdata_0089FFA8 __asm__("rdata_0089FFA8");
extern NFS_COPY_READONLY Rdata_0089FFC0 rdata_0089FFC0 __asm__("rdata_0089FFC0");
extern NFS_COPY_READONLY Rdata_0089FFCC rdata_0089FFCC __asm__("rdata_0089FFCC");
extern NFS_COPY_READONLY Rdata_0089FFE0 rdata_0089FFE0 __asm__("rdata_0089FFE0");
extern NFS_COPY_READONLY Rdata_0089FFF8 rdata_0089FFF8 __asm__("rdata_0089FFF8");
extern NFS_COPY_READONLY Rdata_008A000C rdata_008A000C __asm__("rdata_008A000C");
extern NFS_COPY_READONLY Rdata_008A0024 rdata_008A0024 __asm__("rdata_008A0024");
extern NFS_COPY_READONLY Rdata_008A0034 rdata_008A0034 __asm__("rdata_008A0034");
extern NFS_COPY_READONLY Rdata_008A0040 rdata_008A0040 __asm__("rdata_008A0040");
extern NFS_COPY_READONLY Rdata_008A004C rdata_008A004C __asm__("rdata_008A004C");
extern NFS_COPY_READONLY Rdata_008A005C rdata_008A005C __asm__("rdata_008A005C");
extern NFS_COPY_READONLY Rdata_008A0070 rdata_008A0070 __asm__("rdata_008A0070");
extern NFS_COPY_READONLY Rdata_008A007C rdata_008A007C __asm__("rdata_008A007C");
extern NFS_COPY_READONLY Rdata_008A0084 rdata_008A0084 __asm__("rdata_008A0084");
extern NFS_COPY_READONLY Rdata_008A0090 rdata_008A0090 __asm__("rdata_008A0090");
extern NFS_COPY_READONLY Rdata_008A00A8 rdata_008A00A8 __asm__("rdata_008A00A8");
extern NFS_COPY_READONLY Rdata_008A00B8 rdata_008A00B8 __asm__("rdata_008A00B8");
extern NFS_COPY_READONLY Rdata_008A00CC rdata_008A00CC __asm__("rdata_008A00CC");
extern NFS_COPY_READONLY Rdata_008A00DC rdata_008A00DC __asm__("rdata_008A00DC");
extern NFS_COPY_READONLY Rdata_008A00EC rdata_008A00EC __asm__("rdata_008A00EC");
extern NFS_COPY_READONLY Rdata_008A00F8 rdata_008A00F8 __asm__("rdata_008A00F8");
extern NFS_COPY_READONLY Rdata_008A0104 rdata_008A0104 __asm__("rdata_008A0104");
extern NFS_COPY_READONLY Rdata_008A0114 rdata_008A0114 __asm__("rdata_008A0114");
extern NFS_COPY_READONLY Rdata_008A0128 rdata_008A0128 __asm__("rdata_008A0128");
extern NFS_COPY_READONLY Rdata_008A0138 rdata_008A0138 __asm__("rdata_008A0138");
extern NFS_COPY_READONLY Rdata_008A0148 rdata_008A0148 __asm__("rdata_008A0148");
extern NFS_COPY_READONLY Rdata_008A0158 rdata_008A0158 __asm__("rdata_008A0158");
extern NFS_COPY_READONLY Rdata_008A0174 rdata_008A0174 __asm__("rdata_008A0174");
extern NFS_COPY_READONLY Rdata_008A0188 rdata_008A0188 __asm__("rdata_008A0188");
extern NFS_COPY_READONLY Rdata_008A01A0 rdata_008A01A0 __asm__("rdata_008A01A0");
extern NFS_COPY_READONLY Rdata_008A01B4 rdata_008A01B4 __asm__("rdata_008A01B4");
extern NFS_COPY_READONLY Rdata_008A01C8 rdata_008A01C8 __asm__("rdata_008A01C8");
extern NFS_COPY_READONLY Rdata_008A01D8 rdata_008A01D8 __asm__("rdata_008A01D8");
extern NFS_COPY_READONLY Rdata_008A01E0 rdata_008A01E0 __asm__("rdata_008A01E0");
extern NFS_COPY_READONLY Rdata_008A01EC rdata_008A01EC __asm__("rdata_008A01EC");
extern NFS_COPY_READONLY Rdata_008A0204 rdata_008A0204 __asm__("rdata_008A0204");
extern NFS_COPY_READONLY Rdata_008A0220 rdata_008A0220 __asm__("rdata_008A0220");
extern NFS_COPY_READONLY Rdata_008A0234 rdata_008A0234 __asm__("rdata_008A0234");
extern NFS_COPY_READONLY Rdata_008A0248 rdata_008A0248 __asm__("rdata_008A0248");
extern NFS_COPY_READONLY Rdata_008A025C rdata_008A025C __asm__("rdata_008A025C");
extern NFS_COPY_READONLY Rdata_008A026C rdata_008A026C __asm__("rdata_008A026C");
extern NFS_COPY_READONLY Rdata_008A0280 rdata_008A0280 __asm__("rdata_008A0280");
extern NFS_COPY_READONLY float rdata_008A029C __asm__("rdata_008A029C");
extern NFS_COPY_READONLY Rdata_008A02A0 rdata_008A02A0 __asm__("rdata_008A02A0");
extern NFS_COPY_READONLY Rdata_008A0490 rdata_008A0490 __asm__("rdata_008A0490");
extern NFS_COPY_READONLY Rdata_008A04A4 rdata_008A04A4 __asm__("rdata_008A04A4");
extern NFS_COPY_READONLY Rdata_008A04B8 rdata_008A04B8 __asm__("rdata_008A04B8");
extern NFS_COPY_READONLY Rdata_008A04C4 rdata_008A04C4 __asm__("rdata_008A04C4");
extern NFS_COPY_READONLY Rdata_008A04DC rdata_008A04DC __asm__("rdata_008A04DC");
extern NFS_COPY_READONLY float rdata_008A04EC __asm__("rdata_008A04EC");
extern NFS_COPY_READONLY Rdata_008A0500 rdata_008A0500 __asm__("rdata_008A0500");
extern NFS_COPY_READONLY float rdata_008A050C __asm__("rdata_008A050C");
extern NFS_COPY_READONLY Rdata_008A0510 rdata_008A0510 __asm__("rdata_008A0510");
extern NFS_COPY_READONLY Rdata_008A0524 rdata_008A0524 __asm__("rdata_008A0524");
extern NFS_COPY_READONLY Rdata_008A0548 rdata_008A0548 __asm__("rdata_008A0548");
extern NFS_COPY_READONLY Rdata_008A0554 rdata_008A0554 __asm__("rdata_008A0554");
extern NFS_COPY_READONLY Rdata_008A0568 rdata_008A0568 __asm__("rdata_008A0568");
extern NFS_COPY_READONLY Rdata_008A0580 rdata_008A0580 __asm__("rdata_008A0580");
extern NFS_COPY_READONLY Rdata_008A0598 rdata_008A0598 __asm__("rdata_008A0598");
extern NFS_COPY_READONLY Rdata_008A05A8 rdata_008A05A8 __asm__("rdata_008A05A8");
extern NFS_COPY_READONLY Rdata_008A05B8 rdata_008A05B8 __asm__("rdata_008A05B8");
extern NFS_COPY_READONLY Rdata_008A05D0 rdata_008A05D0 __asm__("rdata_008A05D0");
extern NFS_COPY_READONLY Rdata_008A05D8 rdata_008A05D8 __asm__("rdata_008A05D8");
extern NFS_COPY_READONLY Rdata_008A05E0 rdata_008A05E0 __asm__("rdata_008A05E0");
extern NFS_COPY_READONLY Rdata_008A05E8 rdata_008A05E8 __asm__("rdata_008A05E8");
extern NFS_COPY_READONLY Rdata_008A05F4 rdata_008A05F4 __asm__("rdata_008A05F4");
extern NFS_COPY_READONLY Rdata_008A0600 rdata_008A0600 __asm__("rdata_008A0600");
extern NFS_COPY_READONLY float rdata_008A060C __asm__("rdata_008A060C");
extern NFS_COPY_READONLY Rdata_008A0610 rdata_008A0610 __asm__("rdata_008A0610");
extern NFS_COPY_READONLY Rdata_008A061C rdata_008A061C __asm__("rdata_008A061C");
extern NFS_COPY_READONLY Rdata_008A0624 rdata_008A0624 __asm__("rdata_008A0624");
extern NFS_COPY_READONLY Rdata_008A062C rdata_008A062C __asm__("rdata_008A062C");
extern NFS_COPY_READONLY Rdata_008A0634 rdata_008A0634 __asm__("rdata_008A0634");
extern NFS_COPY_READONLY Rdata_008A063C rdata_008A063C __asm__("rdata_008A063C");
extern NFS_COPY_READONLY Rdata_008A0644 rdata_008A0644 __asm__("rdata_008A0644");
extern NFS_COPY_READONLY Rdata_008A064C rdata_008A064C __asm__("rdata_008A064C");
extern NFS_COPY_READONLY Rdata_008A0654 rdata_008A0654 __asm__("rdata_008A0654");
extern NFS_COPY_READONLY Rdata_008A065C rdata_008A065C __asm__("rdata_008A065C");
extern NFS_COPY_READONLY Rdata_008A0678 rdata_008A0678 __asm__("rdata_008A0678");
extern NFS_COPY_READONLY Rdata_008A06DC rdata_008A06DC __asm__("rdata_008A06DC");
extern NFS_COPY_READONLY Rdata_008A071C rdata_008A071C __asm__("rdata_008A071C");
extern NFS_COPY_READONLY Rdata_008A0758 rdata_008A0758 __asm__("rdata_008A0758");
extern NFS_COPY_READONLY Rdata_008A0770 rdata_008A0770 __asm__("rdata_008A0770");
extern NFS_COPY_READONLY Rdata_008A0788 rdata_008A0788 __asm__("rdata_008A0788");
extern NFS_COPY_READONLY Rdata_008A0B8C rdata_008A0B8C __asm__("rdata_008A0B8C");
extern NFS_COPY_READONLY Rdata_008A0BAC rdata_008A0BAC __asm__("rdata_008A0BAC");
extern NFS_COPY_READONLY uint32_t rdata_008A0BB8 __asm__("rdata_008A0BB8");
extern NFS_COPY_READONLY Rdata_008A0BBC rdata_008A0BBC __asm__("rdata_008A0BBC");
extern NFS_COPY_READONLY Rdata_008A0BCC rdata_008A0BCC __asm__("rdata_008A0BCC");
extern NFS_COPY_READONLY Rdata_008A0BD8 rdata_008A0BD8 __asm__("rdata_008A0BD8");
extern NFS_COPY_READONLY Rdata_008A0BE8 rdata_008A0BE8 __asm__("rdata_008A0BE8");
extern NFS_COPY_READONLY Rdata_008A0BF8 rdata_008A0BF8 __asm__("rdata_008A0BF8");
extern NFS_COPY_READONLY Rdata_008A0C04 rdata_008A0C04 __asm__("rdata_008A0C04");
extern NFS_COPY_READONLY Rdata_008A0C10 rdata_008A0C10 __asm__("rdata_008A0C10");
extern NFS_COPY_READONLY Rdata_008A0C18 rdata_008A0C18 __asm__("rdata_008A0C18");
extern NFS_COPY_READONLY Rdata_008A0C24 rdata_008A0C24 __asm__("rdata_008A0C24");
extern NFS_COPY_READONLY Rdata_008A0C2C rdata_008A0C2C __asm__("rdata_008A0C2C");
extern NFS_COPY_READONLY Rdata_008A0C38 rdata_008A0C38 __asm__("rdata_008A0C38");
extern NFS_COPY_READONLY Rdata_008A0C40 rdata_008A0C40 __asm__("rdata_008A0C40");
extern NFS_COPY_READONLY Rdata_008A0C48 rdata_008A0C48 __asm__("rdata_008A0C48");
extern NFS_COPY_READONLY Rdata_008A0C50 rdata_008A0C50 __asm__("rdata_008A0C50");
extern NFS_COPY_READONLY Rdata_008A0C58 rdata_008A0C58 __asm__("rdata_008A0C58");
extern NFS_COPY_READONLY Rdata_008A0C60 rdata_008A0C60 __asm__("rdata_008A0C60");
extern NFS_COPY_READONLY Rdata_008A0C68 rdata_008A0C68 __asm__("rdata_008A0C68");
extern NFS_COPY_READONLY Rdata_008A0C84 rdata_008A0C84 __asm__("rdata_008A0C84");
extern NFS_COPY_READONLY Rdata_008A0C90 rdata_008A0C90 __asm__("rdata_008A0C90");
extern NFS_COPY_READONLY Rdata_008A0CA4 rdata_008A0CA4 __asm__("rdata_008A0CA4");
extern NFS_COPY_READONLY Rdata_008A0CB0 rdata_008A0CB0 __asm__("rdata_008A0CB0");
extern NFS_COPY_READONLY Rdata_008A0CC0 rdata_008A0CC0 __asm__("rdata_008A0CC0");
extern NFS_COPY_READONLY Rdata_008A0CC8 rdata_008A0CC8 __asm__("rdata_008A0CC8");
extern NFS_COPY_READONLY Rdata_008A0CD0 rdata_008A0CD0 __asm__("rdata_008A0CD0");
extern NFS_COPY_READONLY Rdata_008A0CDC rdata_008A0CDC __asm__("rdata_008A0CDC");
extern NFS_COPY_READONLY Rdata_008A0CE4 rdata_008A0CE4 __asm__("rdata_008A0CE4");
extern NFS_COPY_READONLY Rdata_008A0CF0 rdata_008A0CF0 __asm__("rdata_008A0CF0");
extern NFS_COPY_READONLY Rdata_008A0CF8 rdata_008A0CF8 __asm__("rdata_008A0CF8");
extern NFS_COPY_READONLY Rdata_008A0D00 rdata_008A0D00 __asm__("rdata_008A0D00");
extern NFS_COPY_READONLY Rdata_008A0D48 rdata_008A0D48 __asm__("rdata_008A0D48");
extern NFS_COPY_READONLY Rdata_008A0D54 rdata_008A0D54 __asm__("rdata_008A0D54");
extern NFS_COPY_READONLY Rdata_008A0D5C rdata_008A0D5C __asm__("rdata_008A0D5C");
extern NFS_COPY_READONLY float rdata_008A0D74 __asm__("rdata_008A0D74");
extern NFS_COPY_READONLY Rdata_008A0D80 rdata_008A0D80 __asm__("rdata_008A0D80");
extern NFS_COPY_READONLY Rdata_008A0D88 rdata_008A0D88 __asm__("rdata_008A0D88");
extern NFS_COPY_READONLY Rdata_008A0D90 rdata_008A0D90 __asm__("rdata_008A0D90");
extern NFS_COPY_READONLY Rdata_008A0D98 rdata_008A0D98 __asm__("rdata_008A0D98");
extern NFS_COPY_READONLY Rdata_008A0DB4 rdata_008A0DB4 __asm__("rdata_008A0DB4");
extern NFS_COPY_READONLY Rdata_008A0DD4 rdata_008A0DD4 __asm__("rdata_008A0DD4");
extern NFS_COPY_READONLY Rdata_008A0DE0 rdata_008A0DE0 __asm__("rdata_008A0DE0");
extern NFS_COPY_READONLY Rdata_008A0DEC rdata_008A0DEC __asm__("rdata_008A0DEC");
extern NFS_COPY_READONLY Rdata_008A0E00 rdata_008A0E00 __asm__("rdata_008A0E00");
extern NFS_COPY_READONLY Rdata_008A0ECC rdata_008A0ECC __asm__("rdata_008A0ECC");
extern NFS_COPY_READONLY Rdata_008A0EFC rdata_008A0EFC __asm__("rdata_008A0EFC");
extern NFS_COPY_READONLY Rdata_008A0F18 rdata_008A0F18 __asm__("rdata_008A0F18");
extern NFS_COPY_READONLY Rdata_008A0F24 rdata_008A0F24 __asm__("rdata_008A0F24");
extern NFS_COPY_READONLY Rdata_008A0F30 rdata_008A0F30 __asm__("rdata_008A0F30");
extern NFS_COPY_READONLY Rdata_008A0F4C rdata_008A0F4C __asm__("rdata_008A0F4C");
extern NFS_COPY_READONLY Rdata_008A0F64 rdata_008A0F64 __asm__("rdata_008A0F64");
extern NFS_COPY_READONLY Rdata_008A0F7C rdata_008A0F7C __asm__("rdata_008A0F7C");
extern NFS_COPY_READONLY Rdata_008A0F88 rdata_008A0F88 __asm__("rdata_008A0F88");
extern NFS_COPY_READONLY Rdata_008A0F90 rdata_008A0F90 __asm__("rdata_008A0F90");
extern NFS_COPY_READONLY Rdata_008A0F98 rdata_008A0F98 __asm__("rdata_008A0F98");
extern NFS_COPY_READONLY Rdata_008A0FB0 rdata_008A0FB0 __asm__("rdata_008A0FB0");
extern NFS_COPY_READONLY Rdata_008A0FBC rdata_008A0FBC __asm__("rdata_008A0FBC");
extern NFS_COPY_READONLY Rdata_008A0FEC rdata_008A0FEC __asm__("rdata_008A0FEC");
extern NFS_COPY_READONLY Rdata_008A0FF8 rdata_008A0FF8 __asm__("rdata_008A0FF8");
extern NFS_COPY_READONLY Rdata_008A1008 rdata_008A1008 __asm__("rdata_008A1008");
extern NFS_COPY_READONLY Rdata_008A1014 rdata_008A1014 __asm__("rdata_008A1014");
extern NFS_COPY_READONLY Rdata_008A1020 rdata_008A1020 __asm__("rdata_008A1020");
extern NFS_COPY_READONLY Rdata_008A102C rdata_008A102C __asm__("rdata_008A102C");
extern NFS_COPY_READONLY Rdata_008A1034 rdata_008A1034 __asm__("rdata_008A1034");
extern NFS_COPY_READONLY Rdata_008A1058 rdata_008A1058 __asm__("rdata_008A1058");
extern NFS_COPY_READONLY Rdata_008A1068 rdata_008A1068 __asm__("rdata_008A1068");
extern NFS_COPY_READONLY Rdata_008A108C rdata_008A108C __asm__("rdata_008A108C");
extern NFS_COPY_READONLY Rdata_008A10A8 rdata_008A10A8 __asm__("rdata_008A10A8");
extern NFS_COPY_READONLY Rdata_008A10CC rdata_008A10CC __asm__("rdata_008A10CC");
extern NFS_COPY_READONLY Rdata_008A10F4 rdata_008A10F4 __asm__("rdata_008A10F4");
extern NFS_COPY_READONLY Rdata_008A111C rdata_008A111C __asm__("rdata_008A111C");
extern NFS_COPY_READONLY Rdata_008A1148 rdata_008A1148 __asm__("rdata_008A1148");
extern NFS_COPY_READONLY Rdata_008A1154 rdata_008A1154 __asm__("rdata_008A1154");
extern NFS_COPY_READONLY Rdata_008A1160 rdata_008A1160 __asm__("rdata_008A1160");
extern NFS_COPY_READONLY Rdata_008A1168 rdata_008A1168 __asm__("rdata_008A1168");
extern NFS_COPY_READONLY Rdata_008A1174 rdata_008A1174 __asm__("rdata_008A1174");
extern NFS_COPY_READONLY Rdata_008A1180 rdata_008A1180 __asm__("rdata_008A1180");
extern NFS_COPY_READONLY Rdata_008A118C rdata_008A118C __asm__("rdata_008A118C");
extern NFS_COPY_READONLY Rdata_008A1198 rdata_008A1198 __asm__("rdata_008A1198");
extern NFS_COPY_READONLY Rdata_008A11A0 rdata_008A11A0 __asm__("rdata_008A11A0");
extern NFS_COPY_READONLY Rdata_008A11A8 rdata_008A11A8 __asm__("rdata_008A11A8");
extern NFS_COPY_READONLY Rdata_008A11B0 rdata_008A11B0 __asm__("rdata_008A11B0");
extern NFS_COPY_READONLY Rdata_008A11BC rdata_008A11BC __asm__("rdata_008A11BC");
extern NFS_COPY_READONLY Rdata_008A11C4 rdata_008A11C4 __asm__("rdata_008A11C4");
extern NFS_COPY_READONLY Rdata_008A11CC rdata_008A11CC __asm__("rdata_008A11CC");
extern NFS_COPY_READONLY Rdata_008A11D8 rdata_008A11D8 __asm__("rdata_008A11D8");
extern NFS_COPY_READONLY Rdata_008A11E0 rdata_008A11E0 __asm__("rdata_008A11E0");
extern NFS_COPY_READONLY Rdata_008A11EC rdata_008A11EC __asm__("rdata_008A11EC");
extern NFS_COPY_READONLY Rdata_008A11F4 rdata_008A11F4 __asm__("rdata_008A11F4");
extern NFS_COPY_READONLY Rdata_008A11FC rdata_008A11FC __asm__("rdata_008A11FC");
extern NFS_COPY_READONLY Rdata_008A120C rdata_008A120C __asm__("rdata_008A120C");
extern NFS_COPY_READONLY Rdata_008A1214 rdata_008A1214 __asm__("rdata_008A1214");
extern NFS_COPY_READONLY Rdata_008A121C rdata_008A121C __asm__("rdata_008A121C");
extern NFS_COPY_READONLY Rdata_008A1224 rdata_008A1224 __asm__("rdata_008A1224");
extern NFS_COPY_READONLY Rdata_008A122C rdata_008A122C __asm__("rdata_008A122C");
extern NFS_COPY_READONLY Rdata_008A1238 rdata_008A1238 __asm__("rdata_008A1238");
extern NFS_COPY_READONLY Rdata_008A1244 rdata_008A1244 __asm__("rdata_008A1244");
extern NFS_COPY_READONLY Rdata_008A1258 rdata_008A1258 __asm__("rdata_008A1258");
extern NFS_COPY_READONLY Rdata_008A126C rdata_008A126C __asm__("rdata_008A126C");
extern NFS_COPY_READONLY Rdata_008A1274 rdata_008A1274 __asm__("rdata_008A1274");
extern NFS_COPY_READONLY Rdata_008A1280 rdata_008A1280 __asm__("rdata_008A1280");
extern NFS_COPY_READONLY Rdata_008A128C rdata_008A128C __asm__("rdata_008A128C");
extern NFS_COPY_READONLY Rdata_008A1294 rdata_008A1294 __asm__("rdata_008A1294");
extern NFS_COPY_READONLY Rdata_008A12B0 rdata_008A12B0 __asm__("rdata_008A12B0");
extern NFS_COPY_READONLY Rdata_008A12BC rdata_008A12BC __asm__("rdata_008A12BC");
extern NFS_COPY_READONLY Rdata_008A12D0 rdata_008A12D0 __asm__("rdata_008A12D0");
extern NFS_COPY_READONLY Rdata_008A12E8 rdata_008A12E8 __asm__("rdata_008A12E8");
extern NFS_COPY_READONLY Rdata_008A12F8 rdata_008A12F8 __asm__("rdata_008A12F8");
extern NFS_COPY_READONLY Rdata_008A1304 rdata_008A1304 __asm__("rdata_008A1304");
extern NFS_COPY_READONLY Rdata_008A1314 rdata_008A1314 __asm__("rdata_008A1314");
extern NFS_COPY_READONLY Rdata_008A1320 rdata_008A1320 __asm__("rdata_008A1320");
extern NFS_COPY_READONLY Rdata_008A1348 rdata_008A1348 __asm__("rdata_008A1348");
extern NFS_COPY_READONLY Rdata_008A1358 rdata_008A1358 __asm__("rdata_008A1358");
extern NFS_COPY_READONLY Rdata_008A136C rdata_008A136C __asm__("rdata_008A136C");
extern NFS_COPY_READONLY Rdata_008A1374 rdata_008A1374 __asm__("rdata_008A1374");
extern NFS_COPY_READONLY Rdata_008A1388 rdata_008A1388 __asm__("rdata_008A1388");
extern NFS_COPY_READONLY Rdata_008A139C rdata_008A139C __asm__("rdata_008A139C");
extern NFS_COPY_READONLY Rdata_008A1448 rdata_008A1448 __asm__("rdata_008A1448");
extern NFS_COPY_READONLY Rdata_008A1490 rdata_008A1490 __asm__("rdata_008A1490");
extern NFS_COPY_READONLY Rdata_008A159C rdata_008A159C __asm__("rdata_008A159C");
extern NFS_COPY_READONLY Rdata_008A15A8 rdata_008A15A8 __asm__("rdata_008A15A8");
extern NFS_COPY_READONLY Rdata_008A15B4 rdata_008A15B4 __asm__("rdata_008A15B4");
extern NFS_COPY_READONLY Rdata_008A15C0 rdata_008A15C0 __asm__("rdata_008A15C0");
extern NFS_COPY_READONLY Rdata_008A15C8 rdata_008A15C8 __asm__("rdata_008A15C8");
extern NFS_COPY_READONLY uint32_t rdata_008A15D0 __asm__("rdata_008A15D0");
extern NFS_COPY_READONLY Rdata_008A15D4 rdata_008A15D4 __asm__("rdata_008A15D4");
extern NFS_COPY_READONLY Rdata_008A15F4 rdata_008A15F4 __asm__("rdata_008A15F4");
extern NFS_COPY_READONLY Rdata_008A160C rdata_008A160C __asm__("rdata_008A160C");
extern NFS_COPY_READONLY Rdata_008A161C rdata_008A161C __asm__("rdata_008A161C");
extern NFS_COPY_READONLY Rdata_008A1630 rdata_008A1630 __asm__("rdata_008A1630");
extern NFS_COPY_READONLY Rdata_008A163C rdata_008A163C __asm__("rdata_008A163C");
extern NFS_COPY_READONLY Rdata_008A164C rdata_008A164C __asm__("rdata_008A164C");
extern NFS_COPY_READONLY Rdata_008A1658 rdata_008A1658 __asm__("rdata_008A1658");
extern NFS_COPY_READONLY Rdata_008A1664 rdata_008A1664 __asm__("rdata_008A1664");
extern NFS_COPY_READONLY Rdata_008A1680 rdata_008A1680 __asm__("rdata_008A1680");
extern NFS_COPY_READONLY Rdata_008A1690 rdata_008A1690 __asm__("rdata_008A1690");
extern NFS_COPY_READONLY Rdata_008A16A4 rdata_008A16A4 __asm__("rdata_008A16A4");
extern NFS_COPY_READONLY Rdata_008A16B0 rdata_008A16B0 __asm__("rdata_008A16B0");
extern NFS_COPY_READONLY Rdata_008A16C4 rdata_008A16C4 __asm__("rdata_008A16C4");
extern NFS_COPY_READONLY Rdata_008A16D0 rdata_008A16D0 __asm__("rdata_008A16D0");
extern NFS_COPY_READONLY Rdata_008A173C rdata_008A173C __asm__("rdata_008A173C");
extern NFS_COPY_READONLY Rdata_008A1744 rdata_008A1744 __asm__("rdata_008A1744");
extern NFS_COPY_READONLY Rdata_008A1750 rdata_008A1750 __asm__("rdata_008A1750");
extern NFS_COPY_READONLY Rdata_008A1764 rdata_008A1764 __asm__("rdata_008A1764");
extern NFS_COPY_READONLY Rdata_008A179C rdata_008A179C __asm__("rdata_008A179C");
extern NFS_COPY_READONLY Rdata_008A17D0 rdata_008A17D0 __asm__("rdata_008A17D0");
extern NFS_COPY_READONLY Rdata_008A17E0 rdata_008A17E0 __asm__("rdata_008A17E0");
extern NFS_COPY_READONLY Rdata_008A1810 rdata_008A1810 __asm__("rdata_008A1810");
extern NFS_COPY_READONLY Rdata_008A182C rdata_008A182C __asm__("rdata_008A182C");
extern NFS_COPY_READONLY Rdata_008A183C rdata_008A183C __asm__("rdata_008A183C");
extern NFS_COPY_READONLY Rdata_008A1850 rdata_008A1850 __asm__("rdata_008A1850");
extern NFS_COPY_READONLY Rdata_008A1864 rdata_008A1864 __asm__("rdata_008A1864");
extern NFS_COPY_READONLY Rdata_008A1878 rdata_008A1878 __asm__("rdata_008A1878");
extern NFS_COPY_READONLY Rdata_008A18F0 rdata_008A18F0 __asm__("rdata_008A18F0");
extern NFS_COPY_READONLY Rdata_008A18F8 rdata_008A18F8 __asm__("rdata_008A18F8");
extern NFS_COPY_READONLY Rdata_008A1908 rdata_008A1908 __asm__("rdata_008A1908");
extern NFS_COPY_READONLY Rdata_008A1914 rdata_008A1914 __asm__("rdata_008A1914");
extern NFS_COPY_READONLY Rdata_008A1924 rdata_008A1924 __asm__("rdata_008A1924");
extern NFS_COPY_READONLY Rdata_008A1934 rdata_008A1934 __asm__("rdata_008A1934");
extern NFS_COPY_READONLY Rdata_008A1944 rdata_008A1944 __asm__("rdata_008A1944");
extern NFS_COPY_READONLY Rdata_008A1964 rdata_008A1964 __asm__("rdata_008A1964");
extern NFS_COPY_READONLY Rdata_008A1970 rdata_008A1970 __asm__("rdata_008A1970");
extern NFS_COPY_READONLY Rdata_008A1B68 rdata_008A1B68 __asm__("rdata_008A1B68");
extern NFS_COPY_READONLY Rdata_008A1B70 rdata_008A1B70 __asm__("rdata_008A1B70");
extern NFS_COPY_READONLY Rdata_008A1BAC rdata_008A1BAC __asm__("rdata_008A1BAC");
extern NFS_COPY_READONLY Rdata_008A1BC0 rdata_008A1BC0 __asm__("rdata_008A1BC0");
extern NFS_COPY_READONLY Rdata_008A1BD0 rdata_008A1BD0 __asm__("rdata_008A1BD0");
extern NFS_COPY_READONLY Rdata_008A1BE0 rdata_008A1BE0 __asm__("rdata_008A1BE0");
extern NFS_COPY_READONLY Rdata_008A1BEC rdata_008A1BEC __asm__("rdata_008A1BEC");
extern NFS_COPY_READONLY Rdata_008A1BF4 rdata_008A1BF4 __asm__("rdata_008A1BF4");
extern NFS_COPY_READONLY Rdata_008A1C00 rdata_008A1C00 __asm__("rdata_008A1C00");
extern NFS_COPY_READONLY Rdata_008A1C0C rdata_008A1C0C __asm__("rdata_008A1C0C");
extern NFS_COPY_READONLY Rdata_008A1C20 rdata_008A1C20 __asm__("rdata_008A1C20");
extern NFS_COPY_READONLY Rdata_008A1C34 rdata_008A1C34 __asm__("rdata_008A1C34");
extern NFS_COPY_READONLY Rdata_008A1C48 rdata_008A1C48 __asm__("rdata_008A1C48");
extern NFS_COPY_READONLY Rdata_008A1C84 rdata_008A1C84 __asm__("rdata_008A1C84");
extern NFS_COPY_READONLY Rdata_008A1C94 rdata_008A1C94 __asm__("rdata_008A1C94");
extern NFS_COPY_READONLY Rdata_008A1CDC rdata_008A1CDC __asm__("rdata_008A1CDC");
extern NFS_COPY_READONLY Rdata_008A1D2C rdata_008A1D2C __asm__("rdata_008A1D2C");
extern NFS_COPY_READONLY Rdata_008A1D40 rdata_008A1D40 __asm__("rdata_008A1D40");
extern NFS_COPY_READONLY Rdata_008A1D58 rdata_008A1D58 __asm__("rdata_008A1D58");
extern NFS_COPY_READONLY Rdata_008A1DA8 rdata_008A1DA8 __asm__("rdata_008A1DA8");
extern NFS_COPY_READONLY Rdata_008A1DC8 rdata_008A1DC8 __asm__("rdata_008A1DC8");
extern NFS_COPY_READONLY Rdata_008A1E10 rdata_008A1E10 __asm__("rdata_008A1E10");
extern NFS_COPY_READONLY Rdata_008A1E54 rdata_008A1E54 __asm__("rdata_008A1E54");
extern NFS_COPY_READONLY Rdata_008A1E64 rdata_008A1E64 __asm__("rdata_008A1E64");
extern NFS_COPY_READONLY Rdata_008A1E6C rdata_008A1E6C __asm__("rdata_008A1E6C");
extern NFS_COPY_READONLY Rdata_008A1EB8 rdata_008A1EB8 __asm__("rdata_008A1EB8");
extern NFS_COPY_READONLY Rdata_008A1EC8 rdata_008A1EC8 __asm__("rdata_008A1EC8");
extern NFS_COPY_READONLY Rdata_008A1EE0 rdata_008A1EE0 __asm__("rdata_008A1EE0");
extern NFS_COPY_READONLY Rdata_008A1EF0 rdata_008A1EF0 __asm__("rdata_008A1EF0");
extern NFS_COPY_READONLY Rdata_008A1F08 rdata_008A1F08 __asm__("rdata_008A1F08");
extern NFS_COPY_READONLY Rdata_008A1F14 rdata_008A1F14 __asm__("rdata_008A1F14");
extern NFS_COPY_READONLY Rdata_008A1F2C rdata_008A1F2C __asm__("rdata_008A1F2C");
extern NFS_COPY_READONLY Rdata_008A1F88 rdata_008A1F88 __asm__("rdata_008A1F88");
extern NFS_COPY_READONLY Rdata_008A1F9C rdata_008A1F9C __asm__("rdata_008A1F9C");
extern NFS_COPY_READONLY Rdata_008A1FB8 rdata_008A1FB8 __asm__("rdata_008A1FB8");
extern NFS_COPY_READONLY Rdata_008A1FD0 rdata_008A1FD0 __asm__("rdata_008A1FD0");
extern NFS_COPY_READONLY Rdata_008A1FE0 rdata_008A1FE0 __asm__("rdata_008A1FE0");
extern NFS_COPY_READONLY Rdata_008A1FF4 rdata_008A1FF4 __asm__("rdata_008A1FF4");
extern NFS_COPY_READONLY Rdata_008A2008 rdata_008A2008 __asm__("rdata_008A2008");
extern NFS_COPY_READONLY Rdata_008A201C rdata_008A201C __asm__("rdata_008A201C");
extern NFS_COPY_READONLY Rdata_008A2034 rdata_008A2034 __asm__("rdata_008A2034");
extern NFS_COPY_READONLY Rdata_008A2048 rdata_008A2048 __asm__("rdata_008A2048");
extern NFS_COPY_READONLY Rdata_008A2058 rdata_008A2058 __asm__("rdata_008A2058");
extern NFS_COPY_READONLY Rdata_008A2060 rdata_008A2060 __asm__("rdata_008A2060");
extern NFS_COPY_READONLY Rdata_008A2070 rdata_008A2070 __asm__("rdata_008A2070");
extern NFS_COPY_READONLY Rdata_008A20CC rdata_008A20CC __asm__("rdata_008A20CC");
extern NFS_COPY_READONLY Rdata_008A20EC rdata_008A20EC __asm__("rdata_008A20EC");
extern NFS_COPY_READONLY Rdata_008A210C rdata_008A210C __asm__("rdata_008A210C");
extern NFS_COPY_READONLY Rdata_008A211C rdata_008A211C __asm__("rdata_008A211C");
extern NFS_COPY_READONLY Rdata_008A2138 rdata_008A2138 __asm__("rdata_008A2138");
extern NFS_COPY_READONLY Rdata_008A2148 rdata_008A2148 __asm__("rdata_008A2148");
extern NFS_COPY_READONLY Rdata_008A2160 rdata_008A2160 __asm__("rdata_008A2160");
extern NFS_COPY_READONLY Rdata_008A2170 rdata_008A2170 __asm__("rdata_008A2170");
extern NFS_COPY_READONLY Rdata_008A2188 rdata_008A2188 __asm__("rdata_008A2188");
extern NFS_COPY_READONLY Rdata_008A219C rdata_008A219C __asm__("rdata_008A219C");
extern NFS_COPY_READONLY Rdata_008A21AC rdata_008A21AC __asm__("rdata_008A21AC");
extern NFS_COPY_READONLY Rdata_008A21BC rdata_008A21BC __asm__("rdata_008A21BC");
extern NFS_COPY_READONLY Rdata_008A21CC rdata_008A21CC __asm__("rdata_008A21CC");
extern NFS_COPY_READONLY Rdata_008A21DC rdata_008A21DC __asm__("rdata_008A21DC");
extern NFS_COPY_READONLY Rdata_008A21F0 rdata_008A21F0 __asm__("rdata_008A21F0");
extern NFS_COPY_READONLY Rdata_008A2200 rdata_008A2200 __asm__("rdata_008A2200");
extern NFS_COPY_READONLY Rdata_008A2210 rdata_008A2210 __asm__("rdata_008A2210");
extern NFS_COPY_READONLY Rdata_008A221C rdata_008A221C __asm__("rdata_008A221C");
extern NFS_COPY_READONLY Rdata_008A2228 rdata_008A2228 __asm__("rdata_008A2228");
extern NFS_COPY_READONLY Rdata_008A2238 rdata_008A2238 __asm__("rdata_008A2238");
extern NFS_COPY_READONLY Rdata_008A2248 rdata_008A2248 __asm__("rdata_008A2248");
extern NFS_COPY_READONLY Rdata_008A2268 rdata_008A2268 __asm__("rdata_008A2268");
extern NFS_COPY_READONLY Rdata_008A2278 rdata_008A2278 __asm__("rdata_008A2278");
extern NFS_COPY_READONLY Rdata_008A2288 rdata_008A2288 __asm__("rdata_008A2288");
extern NFS_COPY_READONLY Rdata_008A229C rdata_008A229C __asm__("rdata_008A229C");
extern NFS_COPY_READONLY Rdata_008A22AC rdata_008A22AC __asm__("rdata_008A22AC");
extern NFS_COPY_READONLY Rdata_008A22BC rdata_008A22BC __asm__("rdata_008A22BC");
extern NFS_COPY_READONLY Rdata_008A22CC rdata_008A22CC __asm__("rdata_008A22CC");
extern NFS_COPY_READONLY Rdata_008A22FC rdata_008A22FC __asm__("rdata_008A22FC");
extern NFS_COPY_READONLY Rdata_008A2314 rdata_008A2314 __asm__("rdata_008A2314");
extern NFS_COPY_READONLY Rdata_008A2324 rdata_008A2324 __asm__("rdata_008A2324");
extern NFS_COPY_READONLY Rdata_008A2330 rdata_008A2330 __asm__("rdata_008A2330");
extern NFS_COPY_READONLY Rdata_008A2340 rdata_008A2340 __asm__("rdata_008A2340");
extern NFS_COPY_READONLY Rdata_008A234C rdata_008A234C __asm__("rdata_008A234C");
extern NFS_COPY_READONLY Rdata_008A2384 rdata_008A2384 __asm__("rdata_008A2384");
extern NFS_COPY_READONLY Rdata_008A2398 rdata_008A2398 __asm__("rdata_008A2398");
extern NFS_COPY_READONLY Rdata_008A23B4 rdata_008A23B4 __asm__("rdata_008A23B4");
extern NFS_COPY_READONLY Rdata_008A23C8 rdata_008A23C8 __asm__("rdata_008A23C8");
extern NFS_COPY_READONLY Rdata_008A23E0 rdata_008A23E0 __asm__("rdata_008A23E0");
extern NFS_COPY_READONLY Rdata_008A23F8 rdata_008A23F8 __asm__("rdata_008A23F8");
extern NFS_COPY_READONLY Rdata_008A24A0 rdata_008A24A0 __asm__("rdata_008A24A0");
extern NFS_COPY_READONLY Rdata_008A24AC rdata_008A24AC __asm__("rdata_008A24AC");
extern NFS_COPY_READONLY Rdata_008A24C0 rdata_008A24C0 __asm__("rdata_008A24C0");
extern NFS_COPY_READONLY Rdata_008A24D0 rdata_008A24D0 __asm__("rdata_008A24D0");
extern NFS_COPY_READONLY Rdata_008A24DC rdata_008A24DC __asm__("rdata_008A24DC");
extern NFS_COPY_READONLY Rdata_008A24E8 rdata_008A24E8 __asm__("rdata_008A24E8");
extern NFS_COPY_READONLY Rdata_008A24F8 rdata_008A24F8 __asm__("rdata_008A24F8");
extern NFS_COPY_READONLY Rdata_008A252C rdata_008A252C __asm__("rdata_008A252C");
extern NFS_COPY_READONLY Rdata_008A2538 rdata_008A2538 __asm__("rdata_008A2538");
extern NFS_COPY_READONLY Rdata_008A2568 rdata_008A2568 __asm__("rdata_008A2568");
extern NFS_COPY_READONLY Rdata_008A257C rdata_008A257C __asm__("rdata_008A257C");
extern NFS_COPY_READONLY Rdata_008A258C rdata_008A258C __asm__("rdata_008A258C");
extern NFS_COPY_READONLY Rdata_008A2598 rdata_008A2598 __asm__("rdata_008A2598");
extern NFS_COPY_READONLY Rdata_008A25B8 rdata_008A25B8 __asm__("rdata_008A25B8");
extern NFS_COPY_READONLY Rdata_008A25D0 rdata_008A25D0 __asm__("rdata_008A25D0");
extern NFS_COPY_READONLY uint32_t rdata_008A25DC __asm__("rdata_008A25DC");
extern NFS_COPY_READONLY Rdata_008A25E0 rdata_008A25E0 __asm__("rdata_008A25E0");
extern NFS_COPY_READONLY Rdata_008A25F0 rdata_008A25F0 __asm__("rdata_008A25F0");
extern NFS_COPY_READONLY Rdata_008A2604 rdata_008A2604 __asm__("rdata_008A2604");
extern NFS_COPY_READONLY Rdata_008A2624 rdata_008A2624 __asm__("rdata_008A2624");
extern NFS_COPY_READONLY Rdata_008A2630 rdata_008A2630 __asm__("rdata_008A2630");
extern NFS_COPY_READONLY Rdata_008A2648 rdata_008A2648 __asm__("rdata_008A2648");
extern NFS_COPY_READONLY Rdata_008A265C rdata_008A265C __asm__("rdata_008A265C");
extern NFS_COPY_READONLY Rdata_008A2674 rdata_008A2674 __asm__("rdata_008A2674");
extern NFS_COPY_READONLY Rdata_008A2684 rdata_008A2684 __asm__("rdata_008A2684");
extern NFS_COPY_READONLY Rdata_008A2694 rdata_008A2694 __asm__("rdata_008A2694");
extern NFS_COPY_READONLY Rdata_008A26BC rdata_008A26BC __asm__("rdata_008A26BC");
extern NFS_COPY_READONLY Rdata_008A26E8 rdata_008A26E8 __asm__("rdata_008A26E8");
extern NFS_COPY_READONLY Rdata_008A26F8 rdata_008A26F8 __asm__("rdata_008A26F8");
extern NFS_COPY_READONLY Rdata_008A2704 rdata_008A2704 __asm__("rdata_008A2704");
extern NFS_COPY_READONLY Rdata_008A2718 rdata_008A2718 __asm__("rdata_008A2718");
extern NFS_COPY_READONLY Rdata_008A2728 rdata_008A2728 __asm__("rdata_008A2728");
extern NFS_COPY_READONLY Rdata_008A2734 rdata_008A2734 __asm__("rdata_008A2734");
extern NFS_COPY_READONLY Rdata_008A2744 rdata_008A2744 __asm__("rdata_008A2744");
extern NFS_COPY_READONLY Rdata_008A27A0 rdata_008A27A0 __asm__("rdata_008A27A0");
extern NFS_COPY_READONLY Rdata_008A27A8 rdata_008A27A8 __asm__("rdata_008A27A8");
extern NFS_COPY_READONLY Rdata_008A27BC rdata_008A27BC __asm__("rdata_008A27BC");
extern NFS_COPY_READONLY Rdata_008A29B0 rdata_008A29B0 __asm__("rdata_008A29B0");
extern NFS_COPY_READONLY Rdata_008A29C0 rdata_008A29C0 __asm__("rdata_008A29C0");
extern NFS_COPY_READONLY Rdata_008A29D8 rdata_008A29D8 __asm__("rdata_008A29D8");
extern NFS_COPY_READONLY Rdata_008A29E4 rdata_008A29E4 __asm__("rdata_008A29E4");
extern NFS_COPY_READONLY Rdata_008A29F4 rdata_008A29F4 __asm__("rdata_008A29F4");
extern NFS_COPY_READONLY Rdata_008A2A04 rdata_008A2A04 __asm__("rdata_008A2A04");
extern NFS_COPY_READONLY Rdata_008A2A14 rdata_008A2A14 __asm__("rdata_008A2A14");
extern NFS_COPY_READONLY Rdata_008A2A24 rdata_008A2A24 __asm__("rdata_008A2A24");
extern NFS_COPY_READONLY Rdata_008A2A30 rdata_008A2A30 __asm__("rdata_008A2A30");
extern NFS_COPY_READONLY Rdata_008A2A40 rdata_008A2A40 __asm__("rdata_008A2A40");
extern NFS_COPY_READONLY Rdata_008A2A74 rdata_008A2A74 __asm__("rdata_008A2A74");
extern NFS_COPY_READONLY Rdata_008A2A84 rdata_008A2A84 __asm__("rdata_008A2A84");
extern NFS_COPY_READONLY Rdata_008A2A8C rdata_008A2A8C __asm__("rdata_008A2A8C");
extern NFS_COPY_READONLY Rdata_008A2A94 rdata_008A2A94 __asm__("rdata_008A2A94");
extern NFS_COPY_READONLY Rdata_008A2B28 rdata_008A2B28 __asm__("rdata_008A2B28");
extern NFS_COPY_READONLY Rdata_008A2B30 rdata_008A2B30 __asm__("rdata_008A2B30");
extern NFS_COPY_READONLY Rdata_008A2B38 rdata_008A2B38 __asm__("rdata_008A2B38");
extern NFS_COPY_READONLY Rdata_008A2B40 rdata_008A2B40 __asm__("rdata_008A2B40");
extern NFS_COPY_READONLY Rdata_008A2B48 rdata_008A2B48 __asm__("rdata_008A2B48");
extern NFS_COPY_READONLY Rdata_008A2B58 rdata_008A2B58 __asm__("rdata_008A2B58");
extern NFS_COPY_READONLY Rdata_008A2B64 rdata_008A2B64 __asm__("rdata_008A2B64");
extern NFS_COPY_READONLY Rdata_008A2B74 rdata_008A2B74 __asm__("rdata_008A2B74");
extern NFS_COPY_READONLY Rdata_008A2B80 rdata_008A2B80 __asm__("rdata_008A2B80");
extern NFS_COPY_READONLY Rdata_008A2BA0 rdata_008A2BA0 __asm__("rdata_008A2BA0");
extern NFS_COPY_READONLY Rdata_008A2BE8 rdata_008A2BE8 __asm__("rdata_008A2BE8");
extern NFS_COPY_READONLY Rdata_008A2C14 rdata_008A2C14 __asm__("rdata_008A2C14");
extern NFS_COPY_READONLY Rdata_008A2C68 rdata_008A2C68 __asm__("rdata_008A2C68");
extern NFS_COPY_READONLY Rdata_008A2C94 rdata_008A2C94 __asm__("rdata_008A2C94");
extern NFS_COPY_READONLY Rdata_008A2CA4 rdata_008A2CA4 __asm__("rdata_008A2CA4");
extern NFS_COPY_READONLY Rdata_008A2D00 rdata_008A2D00 __asm__("rdata_008A2D00");
extern NFS_COPY_READONLY Rdata_008A2D0C rdata_008A2D0C __asm__("rdata_008A2D0C");
extern NFS_COPY_READONLY Rdata_008A2D18 rdata_008A2D18 __asm__("rdata_008A2D18");
extern NFS_COPY_READONLY Rdata_008A2D4C rdata_008A2D4C __asm__("rdata_008A2D4C");
extern NFS_COPY_READONLY Rdata_008A2D54 rdata_008A2D54 __asm__("rdata_008A2D54");
extern NFS_COPY_READONLY Rdata_008A2D58 rdata_008A2D58 __asm__("rdata_008A2D58");
extern NFS_COPY_READONLY Rdata_008A2D5C rdata_008A2D5C __asm__("rdata_008A2D5C");
extern NFS_COPY_READONLY Rdata_008A2D68 rdata_008A2D68 __asm__("rdata_008A2D68");
extern NFS_COPY_READONLY Rdata_008A2D74 rdata_008A2D74 __asm__("rdata_008A2D74");
extern NFS_COPY_READONLY Rdata_008A2D80 rdata_008A2D80 __asm__("rdata_008A2D80");
extern NFS_COPY_READONLY Rdata_008A2D8C rdata_008A2D8C __asm__("rdata_008A2D8C");
extern NFS_COPY_READONLY Rdata_008A2D98 rdata_008A2D98 __asm__("rdata_008A2D98");
extern NFS_COPY_READONLY Rdata_008A2DA4 rdata_008A2DA4 __asm__("rdata_008A2DA4");
extern NFS_COPY_READONLY Rdata_008A2DB8 rdata_008A2DB8 __asm__("rdata_008A2DB8");
extern NFS_COPY_READONLY Rdata_008A2DCC rdata_008A2DCC __asm__("rdata_008A2DCC");
extern NFS_COPY_READONLY Rdata_008A2DE0 rdata_008A2DE0 __asm__("rdata_008A2DE0");
extern NFS_COPY_READONLY Rdata_008A2DEC rdata_008A2DEC __asm__("rdata_008A2DEC");
extern NFS_COPY_READONLY Rdata_008A2E54 rdata_008A2E54 __asm__("rdata_008A2E54");
extern NFS_COPY_READONLY Rdata_008A2E5C rdata_008A2E5C __asm__("rdata_008A2E5C");
extern NFS_COPY_READONLY Rdata_008A2E68 rdata_008A2E68 __asm__("rdata_008A2E68");
extern NFS_COPY_READONLY Rdata_008A2E70 rdata_008A2E70 __asm__("rdata_008A2E70");
extern NFS_COPY_READONLY Rdata_008A2E78 rdata_008A2E78 __asm__("rdata_008A2E78");
extern NFS_COPY_READONLY Rdata_008A2E84 rdata_008A2E84 __asm__("rdata_008A2E84");
extern NFS_COPY_READONLY Rdata_008A2E90 rdata_008A2E90 __asm__("rdata_008A2E90");
extern NFS_COPY_READONLY Rdata_008A2EA0 rdata_008A2EA0 __asm__("rdata_008A2EA0");
extern NFS_COPY_READONLY Rdata_008A2EB8 rdata_008A2EB8 __asm__("rdata_008A2EB8");
extern NFS_COPY_READONLY Rdata_008A2ECC rdata_008A2ECC __asm__("rdata_008A2ECC");
extern NFS_COPY_READONLY Rdata_008A2ED8 rdata_008A2ED8 __asm__("rdata_008A2ED8");
extern NFS_COPY_READONLY Rdata_008A2EE0 rdata_008A2EE0 __asm__("rdata_008A2EE0");
extern NFS_COPY_READONLY Rdata_008A2EE8 rdata_008A2EE8 __asm__("rdata_008A2EE8");
extern NFS_COPY_READONLY Rdata_008A2EF8 rdata_008A2EF8 __asm__("rdata_008A2EF8");
extern NFS_COPY_READONLY Rdata_008A2F00 rdata_008A2F00 __asm__("rdata_008A2F00");
extern NFS_COPY_READONLY Rdata_008A2F08 rdata_008A2F08 __asm__("rdata_008A2F08");
extern NFS_COPY_READONLY Rdata_008A2F14 rdata_008A2F14 __asm__("rdata_008A2F14");
extern NFS_COPY_READONLY Rdata_008A2F24 rdata_008A2F24 __asm__("rdata_008A2F24");
extern NFS_COPY_READONLY Rdata_008A2F30 rdata_008A2F30 __asm__("rdata_008A2F30");
extern NFS_COPY_READONLY Rdata_008A2F44 rdata_008A2F44 __asm__("rdata_008A2F44");
extern NFS_COPY_READONLY Rdata_008A2F50 rdata_008A2F50 __asm__("rdata_008A2F50");
extern NFS_COPY_READONLY Rdata_008A2F58 rdata_008A2F58 __asm__("rdata_008A2F58");
extern NFS_COPY_READONLY Rdata_008A2F64 rdata_008A2F64 __asm__("rdata_008A2F64");
extern NFS_COPY_READONLY Rdata_008A2F70 rdata_008A2F70 __asm__("rdata_008A2F70");
extern NFS_COPY_READONLY Rdata_008A2F78 rdata_008A2F78 __asm__("rdata_008A2F78");
extern NFS_COPY_READONLY Rdata_008A2F84 rdata_008A2F84 __asm__("rdata_008A2F84");
extern NFS_COPY_READONLY Rdata_008A6C3C rdata_008A6C3C __asm__("rdata_008A6C3C");
extern NFS_COPY_READONLY Rdata_008A7258 rdata_008A7258 __asm__("rdata_008A7258");
extern NFS_COPY_READONLY Rdata_008A7ACC rdata_008A7ACC __asm__("rdata_008A7ACC");
extern NFS_COPY_READONLY Rdata_008A7AE4 rdata_008A7AE4 __asm__("rdata_008A7AE4");
extern NFS_COPY_READONLY Rdata_008A8608 rdata_008A8608 __asm__("rdata_008A8608");
extern NFS_COPY_READONLY Rdata_008A8624 rdata_008A8624 __asm__("rdata_008A8624");
extern NFS_COPY_READONLY Rdata_008A863C rdata_008A863C __asm__("rdata_008A863C");
extern NFS_COPY_READONLY Rdata_008A8654 rdata_008A8654 __asm__("rdata_008A8654");
extern NFS_COPY_READONLY Rdata_008A866C rdata_008A866C __asm__("rdata_008A866C");
extern NFS_COPY_READONLY Rdata_008A8D30 rdata_008A8D30 __asm__("rdata_008A8D30");
extern NFS_COPY_READONLY Rdata_008A8D4C rdata_008A8D4C __asm__("rdata_008A8D4C");
extern NFS_COPY_READONLY Rdata_008A8DD0 rdata_008A8DD0 __asm__("rdata_008A8DD0");
extern NFS_COPY_READONLY Rdata_008A92A8 rdata_008A92A8 __asm__("rdata_008A92A8");
extern NFS_COPY_READONLY Rdata_008ADF48 rdata_008ADF48 __asm__("rdata_008ADF48");
extern NFS_COPY_READONLY Rdata_008AEBAC rdata_008AEBAC __asm__("rdata_008AEBAC");
extern NFS_COPY_READONLY Rdata_008AF5D8 rdata_008AF5D8 __asm__("rdata_008AF5D8");
extern NFS_COPY_READONLY Rdata_008AF5EC rdata_008AF5EC __asm__("rdata_008AF5EC");
extern NFS_COPY_READONLY Rdata_008AF5F8 rdata_008AF5F8 __asm__("rdata_008AF5F8");
extern NFS_COPY_READONLY Rdata_008AF604 rdata_008AF604 __asm__("rdata_008AF604");
extern NFS_COPY_READONLY Rdata_008AF610 rdata_008AF610 __asm__("rdata_008AF610");
extern NFS_COPY_READONLY Rdata_008AF61C rdata_008AF61C __asm__("rdata_008AF61C");
extern NFS_COPY_READONLY Rdata_008AF628 rdata_008AF628 __asm__("rdata_008AF628");
extern NFS_COPY_READONLY Rdata_008AF6A0 rdata_008AF6A0 __asm__("rdata_008AF6A0");
extern NFS_COPY_READONLY Rdata_008AF6A8 rdata_008AF6A8 __asm__("rdata_008AF6A8");
extern NFS_COPY_READONLY Rdata_008AF6DC rdata_008AF6DC __asm__("rdata_008AF6DC");
extern NFS_COPY_READONLY Rdata_008AF710 rdata_008AF710 __asm__("rdata_008AF710");
extern NFS_COPY_READONLY Rdata_008AF744 rdata_008AF744 __asm__("rdata_008AF744");
extern NFS_COPY_READONLY Rdata_008AF77C rdata_008AF77C __asm__("rdata_008AF77C");
extern NFS_COPY_READONLY Rdata_008AF7B0 rdata_008AF7B0 __asm__("rdata_008AF7B0");
extern NFS_COPY_READONLY Rdata_008AF7E4 rdata_008AF7E4 __asm__("rdata_008AF7E4");
extern NFS_COPY_READONLY Rdata_008AF818 rdata_008AF818 __asm__("rdata_008AF818");
extern NFS_COPY_READONLY Rdata_008AF84C rdata_008AF84C __asm__("rdata_008AF84C");
extern NFS_COPY_READONLY Rdata_008AF880 rdata_008AF880 __asm__("rdata_008AF880");
extern NFS_COPY_READONLY Rdata_008AF8B4 rdata_008AF8B4 __asm__("rdata_008AF8B4");
extern NFS_COPY_READONLY Rdata_008AF8E8 rdata_008AF8E8 __asm__("rdata_008AF8E8");
extern NFS_COPY_READONLY Rdata_008AF91C rdata_008AF91C __asm__("rdata_008AF91C");
extern NFS_COPY_READONLY Rdata_008AF950 rdata_008AF950 __asm__("rdata_008AF950");
extern NFS_COPY_READONLY Rdata_008AFEC0 rdata_008AFEC0 __asm__("rdata_008AFEC0");
extern NFS_COPY_READONLY Rdata_008B4C4C rdata_008B4C4C __asm__("rdata_008B4C4C");
extern NFS_COPY_READONLY Rdata_008B4C58 rdata_008B4C58 __asm__("rdata_008B4C58");
extern NFS_COPY_READONLY Rdata_008B5120 rdata_008B5120 __asm__("rdata_008B5120");
extern NFS_COPY_READONLY Rdata_008B5134 rdata_008B5134 __asm__("rdata_008B5134");
extern NFS_COPY_READONLY Rdata_008B5148 rdata_008B5148 __asm__("rdata_008B5148");
extern NFS_COPY_READONLY Rdata_008B515C rdata_008B515C __asm__("rdata_008B515C");
extern NFS_COPY_READONLY Rdata_008B5164 rdata_008B5164 __asm__("rdata_008B5164");
extern NFS_COPY_READONLY uint32_t rdata_008B516C __asm__("rdata_008B516C");
extern NFS_COPY_READONLY Rdata_008B6948 rdata_008B6948 __asm__("rdata_008B6948");
extern NFS_COPY_READONLY Rdata_008B6958 rdata_008B6958 __asm__("rdata_008B6958");
extern NFS_COPY_READONLY Rdata_008B6968 rdata_008B6968 __asm__("rdata_008B6968");
extern NFS_COPY_READONLY Rdata_008B6978 rdata_008B6978 __asm__("rdata_008B6978");
extern NFS_COPY_READONLY Rdata_008B6988 rdata_008B6988 __asm__("rdata_008B6988");
extern NFS_COPY_READONLY Rdata_008B6990 rdata_008B6990 __asm__("rdata_008B6990");
extern NFS_COPY_READONLY Rdata_008B69A4 rdata_008B69A4 __asm__("rdata_008B69A4");
extern NFS_COPY_READONLY Rdata_008B69D4 rdata_008B69D4 __asm__("rdata_008B69D4");
extern NFS_COPY_READONLY Rdata_008B6EC0 rdata_008B6EC0 __asm__("rdata_008B6EC0");
extern NFS_COPY_READONLY Rdata_008B71E8 rdata_008B71E8 __asm__("rdata_008B71E8");
extern NFS_COPY_READONLY Rdata_008B71F7 rdata_008B71F7 __asm__("rdata_008B71F7");
extern NFS_COPY_READONLY Rdata_008B7200 rdata_008B7200 __asm__("rdata_008B7200");
extern NFS_COPY_READONLY Rdata_008B7210 rdata_008B7210 __asm__("rdata_008B7210");
extern NFS_COPY_READONLY Rdata_008B7218 rdata_008B7218 __asm__("rdata_008B7218");
extern NFS_COPY_READONLY Rdata_008B722C rdata_008B722C __asm__("rdata_008B722C");
extern NFS_COPY_READONLY Rdata_008B7240 rdata_008B7240 __asm__("rdata_008B7240");
extern NFS_COPY_READONLY Rdata_008B724C rdata_008B724C __asm__("rdata_008B724C");
extern NFS_COPY_READONLY Rdata_008B7258 rdata_008B7258 __asm__("rdata_008B7258");
extern NFS_COPY_READONLY Rdata_008B7260 rdata_008B7260 __asm__("rdata_008B7260");
extern NFS_COPY_READONLY Rdata_008B726C rdata_008B726C __asm__("rdata_008B726C");
extern NFS_COPY_READONLY Rdata_008B7274 rdata_008B7274 __asm__("rdata_008B7274");
extern NFS_COPY_READONLY Rdata_008B727C rdata_008B727C __asm__("rdata_008B727C");
extern NFS_COPY_READONLY Rdata_008B7284 rdata_008B7284 __asm__("rdata_008B7284");
extern NFS_COPY_READONLY Rdata_008B728C rdata_008B728C __asm__("rdata_008B728C");
extern NFS_COPY_READONLY Rdata_008B7294 rdata_008B7294 __asm__("rdata_008B7294");
extern NFS_COPY_READONLY Rdata_008B729C rdata_008B729C __asm__("rdata_008B729C");
extern NFS_COPY_READONLY Rdata_008B72A4 rdata_008B72A4 __asm__("rdata_008B72A4");
extern NFS_COPY_READONLY Rdata_008B72AC rdata_008B72AC __asm__("rdata_008B72AC");
extern NFS_COPY_READONLY Rdata_008B72B8 rdata_008B72B8 __asm__("rdata_008B72B8");
extern NFS_COPY_READONLY Rdata_008B72D8 rdata_008B72D8 __asm__("rdata_008B72D8");
extern NFS_COPY_READONLY Rdata_008B72EC rdata_008B72EC __asm__("rdata_008B72EC");
extern NFS_COPY_READONLY Rdata_008B72F4 rdata_008B72F4 __asm__("rdata_008B72F4");
extern NFS_COPY_READONLY Rdata_008B72FC rdata_008B72FC __asm__("rdata_008B72FC");
extern NFS_COPY_READONLY Rdata_008B7304 rdata_008B7304 __asm__("rdata_008B7304");
extern NFS_COPY_READONLY Rdata_008B730C rdata_008B730C __asm__("rdata_008B730C");
extern NFS_COPY_READONLY Rdata_008B7314 rdata_008B7314 __asm__("rdata_008B7314");
extern NFS_COPY_READONLY Rdata_008B7328 rdata_008B7328 __asm__("rdata_008B7328");
extern NFS_COPY_READONLY Rdata_008B7334 rdata_008B7334 __asm__("rdata_008B7334");
extern NFS_COPY_READONLY Rdata_008B7348 rdata_008B7348 __asm__("rdata_008B7348");
extern NFS_COPY_READONLY Rdata_008B7358 rdata_008B7358 __asm__("rdata_008B7358");
extern NFS_COPY_READONLY Rdata_008B7368 rdata_008B7368 __asm__("rdata_008B7368");
extern NFS_COPY_READONLY Rdata_008B737C rdata_008B737C __asm__("rdata_008B737C");
extern NFS_COPY_READONLY Rdata_008B7390 rdata_008B7390 __asm__("rdata_008B7390");
extern NFS_COPY_READONLY Rdata_008B73A8 rdata_008B73A8 __asm__("rdata_008B73A8");
extern NFS_COPY_READONLY Rdata_008B73B8 rdata_008B73B8 __asm__("rdata_008B73B8");
extern NFS_COPY_READONLY Rdata_008B73C8 rdata_008B73C8 __asm__("rdata_008B73C8");
extern NFS_COPY_READONLY Rdata_008B73E0 rdata_008B73E0 __asm__("rdata_008B73E0");
extern NFS_COPY_READONLY Rdata_008B73F8 rdata_008B73F8 __asm__("rdata_008B73F8");
extern NFS_COPY_READONLY Rdata_008B7410 rdata_008B7410 __asm__("rdata_008B7410");
extern NFS_COPY_READONLY Rdata_008B7424 rdata_008B7424 __asm__("rdata_008B7424");
extern NFS_COPY_READONLY Rdata_008B7434 rdata_008B7434 __asm__("rdata_008B7434");
extern NFS_COPY_READONLY Rdata_008B74E4 rdata_008B74E4 __asm__("rdata_008B74E4");
extern NFS_COPY_READONLY Rdata_008B7500 rdata_008B7500 __asm__("rdata_008B7500");
extern NFS_COPY_READONLY Rdata_008B750C rdata_008B750C __asm__("rdata_008B750C");
extern NFS_COPY_READONLY Rdata_008B7518 rdata_008B7518 __asm__("rdata_008B7518");
extern NFS_COPY_READONLY Rdata_008B75A4 rdata_008B75A4 __asm__("rdata_008B75A4");
extern NFS_COPY_READONLY Rdata_008B75C4 rdata_008B75C4 __asm__("rdata_008B75C4");
extern NFS_COPY_READONLY Rdata_008B75E0 rdata_008B75E0 __asm__("rdata_008B75E0");
extern NFS_COPY_READONLY Rdata_008B7658 rdata_008B7658 __asm__("rdata_008B7658");
extern NFS_COPY_READONLY Rdata_008B7670 rdata_008B7670 __asm__("rdata_008B7670");
extern NFS_COPY_READONLY Rdata_008B79C0 rdata_008B79C0 __asm__("rdata_008B79C0");
extern NFS_COPY_READONLY Rdata_008B79EC rdata_008B79EC __asm__("rdata_008B79EC");
extern NFS_COPY_READONLY Rdata_008B7A14 rdata_008B7A14 __asm__("rdata_008B7A14");
extern NFS_COPY_READONLY Rdata_008B7A20 rdata_008B7A20 __asm__("rdata_008B7A20");
extern NFS_COPY_READONLY Rdata_008B7A2C rdata_008B7A2C __asm__("rdata_008B7A2C");
extern NFS_COPY_READONLY Rdata_008B7A34 rdata_008B7A34 __asm__("rdata_008B7A34");
extern NFS_COPY_READONLY Rdata_008B7A40 rdata_008B7A40 __asm__("rdata_008B7A40");
extern NFS_COPY_READONLY Rdata_008B7A64 rdata_008B7A64 __asm__("rdata_008B7A64");
extern NFS_COPY_READONLY float rdata_008B7A74 __asm__("rdata_008B7A74");
extern NFS_COPY_READONLY Rdata_008B7A78 rdata_008B7A78 __asm__("rdata_008B7A78");
extern NFS_COPY_READONLY Rdata_008B7A84 rdata_008B7A84 __asm__("rdata_008B7A84");
extern NFS_COPY_READONLY Rdata_008B7A90 rdata_008B7A90 __asm__("rdata_008B7A90");
extern NFS_COPY_READONLY Rdata_008B7AB8 rdata_008B7AB8 __asm__("rdata_008B7AB8");
extern NFS_COPY_READONLY Rdata_008B7AC8 rdata_008B7AC8 __asm__("rdata_008B7AC8");
extern NFS_COPY_READONLY Rdata_008B7AD8 rdata_008B7AD8 __asm__("rdata_008B7AD8");
extern NFS_COPY_READONLY Rdata_008B7AEC rdata_008B7AEC __asm__("rdata_008B7AEC");
extern NFS_COPY_READONLY Rdata_008B7AF4 rdata_008B7AF4 __asm__("rdata_008B7AF4");
extern NFS_COPY_READONLY Rdata_008B7B08 rdata_008B7B08 __asm__("rdata_008B7B08");
extern NFS_COPY_READONLY Rdata_008B7B10 rdata_008B7B10 __asm__("rdata_008B7B10");
extern NFS_COPY_READONLY Rdata_008B7B20 rdata_008B7B20 __asm__("rdata_008B7B20");
extern NFS_COPY_READONLY Rdata_008B7B28 rdata_008B7B28 __asm__("rdata_008B7B28");
extern NFS_COPY_READONLY Rdata_008B7B3C rdata_008B7B3C __asm__("rdata_008B7B3C");
extern NFS_COPY_READONLY Rdata_008B7B54 rdata_008B7B54 __asm__("rdata_008B7B54");
extern NFS_COPY_READONLY Rdata_008B7B60 rdata_008B7B60 __asm__("rdata_008B7B60");
extern NFS_COPY_READONLY Rdata_008B7B70 rdata_008B7B70 __asm__("rdata_008B7B70");
extern NFS_COPY_READONLY Rdata_008B7B80 rdata_008B7B80 __asm__("rdata_008B7B80");
extern NFS_COPY_READONLY Rdata_008B7B8C rdata_008B7B8C __asm__("rdata_008B7B8C");
extern NFS_COPY_READONLY Rdata_008B7B9C rdata_008B7B9C __asm__("rdata_008B7B9C");
extern NFS_COPY_READONLY Rdata_008B7BB0 rdata_008B7BB0 __asm__("rdata_008B7BB0");
extern NFS_COPY_READONLY Rdata_008B7BC0 rdata_008B7BC0 __asm__("rdata_008B7BC0");
extern NFS_COPY_READONLY Rdata_008B7BD0 rdata_008B7BD0 __asm__("rdata_008B7BD0");
extern NFS_COPY_READONLY Rdata_008B7BE4 rdata_008B7BE4 __asm__("rdata_008B7BE4");
extern NFS_COPY_READONLY Rdata_008B7BF0 rdata_008B7BF0 __asm__("rdata_008B7BF0");
extern NFS_COPY_READONLY Rdata_008B7BFC rdata_008B7BFC __asm__("rdata_008B7BFC");
extern NFS_COPY_READONLY Rdata_008B7C08 rdata_008B7C08 __asm__("rdata_008B7C08");
extern NFS_COPY_READONLY Rdata_008B7C18 rdata_008B7C18 __asm__("rdata_008B7C18");
extern NFS_COPY_READONLY Rdata_008B7C28 rdata_008B7C28 __asm__("rdata_008B7C28");
extern NFS_COPY_READONLY Rdata_008B7C3C rdata_008B7C3C __asm__("rdata_008B7C3C");
extern NFS_COPY_READONLY Rdata_008B7C50 rdata_008B7C50 __asm__("rdata_008B7C50");
extern NFS_COPY_READONLY Rdata_008B7C5C rdata_008B7C5C __asm__("rdata_008B7C5C");
extern NFS_COPY_READONLY Rdata_008B7C68 rdata_008B7C68 __asm__("rdata_008B7C68");
extern NFS_COPY_READONLY Rdata_008B7C78 rdata_008B7C78 __asm__("rdata_008B7C78");
extern NFS_COPY_READONLY Rdata_008B7C8C rdata_008B7C8C __asm__("rdata_008B7C8C");
extern NFS_COPY_READONLY Rdata_008B7C9C rdata_008B7C9C __asm__("rdata_008B7C9C");
extern NFS_COPY_READONLY Rdata_008B7CA8 rdata_008B7CA8 __asm__("rdata_008B7CA8");
extern NFS_COPY_READONLY Rdata_008B7CB8 rdata_008B7CB8 __asm__("rdata_008B7CB8");
extern NFS_COPY_READONLY Rdata_008B7CC8 rdata_008B7CC8 __asm__("rdata_008B7CC8");
extern NFS_COPY_READONLY Rdata_008B7CD8 rdata_008B7CD8 __asm__("rdata_008B7CD8");
extern NFS_COPY_READONLY Rdata_008B7CE4 rdata_008B7CE4 __asm__("rdata_008B7CE4");
extern NFS_COPY_READONLY Rdata_008B7CF4 rdata_008B7CF4 __asm__("rdata_008B7CF4");
extern NFS_COPY_READONLY Rdata_008B7D00 rdata_008B7D00 __asm__("rdata_008B7D00");
extern NFS_COPY_READONLY Rdata_008B7D0C rdata_008B7D0C __asm__("rdata_008B7D0C");
extern NFS_COPY_READONLY Rdata_008B7D18 rdata_008B7D18 __asm__("rdata_008B7D18");
extern NFS_COPY_READONLY Rdata_008B7D24 rdata_008B7D24 __asm__("rdata_008B7D24");
extern NFS_COPY_READONLY Rdata_008B7D34 rdata_008B7D34 __asm__("rdata_008B7D34");
extern NFS_COPY_READONLY Rdata_008B7D3C rdata_008B7D3C __asm__("rdata_008B7D3C");
extern NFS_COPY_READONLY Rdata_008B7D74 rdata_008B7D74 __asm__("rdata_008B7D74");
extern NFS_COPY_READONLY Rdata_008B7D94 rdata_008B7D94 __asm__("rdata_008B7D94");
extern NFS_COPY_READONLY Rdata_008B7DA0 rdata_008B7DA0 __asm__("rdata_008B7DA0");
extern NFS_COPY_READONLY Rdata_008B7DB0 rdata_008B7DB0 __asm__("rdata_008B7DB0");
extern NFS_COPY_READONLY Rdata_008B7DBC rdata_008B7DBC __asm__("rdata_008B7DBC");
extern NFS_COPY_READONLY Rdata_008B7DD8 rdata_008B7DD8 __asm__("rdata_008B7DD8");
extern NFS_COPY_READONLY Rdata_008B7DF8 rdata_008B7DF8 __asm__("rdata_008B7DF8");
extern NFS_COPY_READONLY Rdata_008B7E84 rdata_008B7E84 __asm__("rdata_008B7E84");
extern NFS_COPY_READONLY Rdata_008B7EF8 rdata_008B7EF8 __asm__("rdata_008B7EF8");
extern NFS_COPY_READONLY Rdata_008B7F44 rdata_008B7F44 __asm__("rdata_008B7F44");
extern NFS_COPY_READONLY Rdata_008B7F8C rdata_008B7F8C __asm__("rdata_008B7F8C");
extern NFS_COPY_READONLY Rdata_008B7FA0 rdata_008B7FA0 __asm__("rdata_008B7FA0");
extern NFS_COPY_READONLY Rdata_008B801C rdata_008B801C __asm__("rdata_008B801C");
extern NFS_COPY_READONLY Rdata_008B8034 rdata_008B8034 __asm__("rdata_008B8034");
extern NFS_COPY_READONLY Rdata_008B8044 rdata_008B8044 __asm__("rdata_008B8044");
extern NFS_COPY_READONLY Rdata_008B8054 rdata_008B8054 __asm__("rdata_008B8054");
extern NFS_COPY_READONLY Rdata_008C2714 rdata_008C2714 __asm__("rdata_008C2714");
extern NFS_COPY_READONLY Rdata_008C67D4 rdata_008C67D4 __asm__("rdata_008C67D4");
extern NFS_COPY_READONLY Rdata_008C67DC rdata_008C67DC __asm__("rdata_008C67DC");
extern NFS_COPY_READONLY Rdata_008C67EC rdata_008C67EC __asm__("rdata_008C67EC");
extern NfsPtr data_008F3220 __asm__("data_008F3220");
extern NfsPtr data_008F3224 __asm__("data_008F3224");
extern NfsPtr data_008F3228 __asm__("data_008F3228");
extern Data_008F3254 data_008F3254 __asm__("data_008F3254");
extern NfsPtr data_008F325C __asm__("data_008F325C");
extern NfsPtr data_008F3260 __asm__("data_008F3260");
extern NfsPtr data_008F3264 __asm__("data_008F3264");
extern NfsPtr data_008F3268 __asm__("data_008F3268");
extern Data_008F326C data_008F326C __asm__("data_008F326C");
extern NfsPtr data_008F3274 __asm__("data_008F3274");
extern NfsPtr data_008F3278 __asm__("data_008F3278");
extern NfsPtr data_008F327C __asm__("data_008F327C");
extern NfsPtr data_008F3280 __asm__("data_008F3280");
extern NfsPtr data_008F3284 __asm__("data_008F3284");
extern Data_008F3288 data_008F3288 __asm__("data_008F3288");
extern Data_008F32B4 data_008F32B4 __asm__("data_008F32B4");
extern Data_008F32BC data_008F32BC __asm__("data_008F32BC");
extern uint32_t data_008F32FC __asm__("data_008F32FC");
extern Data_008F3300 data_008F3300 __asm__("data_008F3300");
extern Data_008F3320 data_008F3320 __asm__("data_008F3320");
extern Data_008F3378 data_008F3378 __asm__("data_008F3378");
extern Data_008F3384 data_008F3384 __asm__("data_008F3384");
extern Data_008F3390 data_008F3390 __asm__("data_008F3390");
extern Data_008F339C data_008F339C __asm__("data_008F339C");
extern Data_008F33D8 data_008F33D8 __asm__("data_008F33D8");
extern Data_008F3738 data_008F3738 __asm__("data_008F3738");
extern uint32_t data_008F374C __asm__("data_008F374C");
extern Data_008F3750 data_008F3750 __asm__("data_008F3750");
extern Data_008F3790 data_008F3790 __asm__("data_008F3790");
extern Data_008F37D0 data_008F37D0 __asm__("data_008F37D0");
extern NfsPtr data_008F3810 __asm__("data_008F3810");
extern Data_008F3948 data_008F3948 __asm__("data_008F3948");
extern Data_008F399C data_008F399C __asm__("data_008F399C");
extern Data_008F3A24 data_008F3A24 __asm__("data_008F3A24");
extern float data_008F3AA8 __asm__("data_008F3AA8");
extern Data_008F3AAC data_008F3AAC __asm__("data_008F3AAC");
extern Data_008F3AB0 data_008F3AB0 __asm__("data_008F3AB0");
extern Data_008F3C1C data_008F3C1C __asm__("data_008F3C1C");
extern float data_008F3C40 __asm__("data_008F3C40");
extern NfsPtr data_008F3C48 __asm__("data_008F3C48");
extern NfsPtr data_008F3C4C __asm__("data_008F3C4C");
extern NfsPtr data_008F3C50 __asm__("data_008F3C50");
extern NfsPtr data_008F4000 __asm__("data_008F4000");
extern uint32_t data_008F4004 __asm__("data_008F4004");
extern uint32_t data_008F41C0 __asm__("data_008F41C0");
extern Data_008F41C4 data_008F41C4 __asm__("data_008F41C4");
extern Data_008F41CC data_008F41CC __asm__("data_008F41CC");
extern Data_008F41F8 data_008F41F8 __asm__("data_008F41F8");
extern uint32_t data_008F42BC __asm__("data_008F42BC");
extern float data_008F42C0 __asm__("data_008F42C0");
extern Data_008F42EC data_008F42EC __asm__("data_008F42EC");
extern Data_008F430C data_008F430C __asm__("data_008F430C");
extern float data_008F4310 __asm__("data_008F4310");
extern uint32_t data_008F4314 __asm__("data_008F4314");
extern Data_008F4318 data_008F4318 __asm__("data_008F4318");
extern Data_008F48E8 data_008F48E8 __asm__("data_008F48E8");
extern Data_008F5007 data_008F5007 __asm__("data_008F5007");
extern Data_008F5108 data_008F5108 __asm__("data_008F5108");
extern Data_008F5360 data_008F5360 __asm__("data_008F5360");
extern NfsCodePtr data_008F56A4 __asm__("data_008F56A4");
extern uint32_t data_008F56C4 __asm__("data_008F56C4");
extern uint32_t data_008F578C __asm__("data_008F578C");
extern Data_008F5790 data_008F5790 __asm__("data_008F5790");
extern uint32_t data_008F5798 __asm__("data_008F5798");
extern NfsPtr data_008F579C __asm__("data_008F579C");
extern NfsPtr data_008F57A0 __asm__("data_008F57A0");
extern NfsPtr data_008F57A4 __asm__("data_008F57A4");
extern NfsPtr data_008F57A8 __asm__("data_008F57A8");
extern NfsPtr data_008F57AC __asm__("data_008F57AC");
extern NfsPtr data_008F7ED4 __asm__("data_008F7ED4");
extern Data_008F8688 data_008F8688 __asm__("data_008F8688");
extern Data_008F9414 data_008F9414 __asm__("data_008F9414");
extern Data_008F942C data_008F942C __asm__("data_008F942C");
extern Data_008FAE44 data_008FAE44 __asm__("data_008FAE44");
extern uint32_t data_008FAE48 __asm__("data_008FAE48");
extern uint32_t data_008FAE4C __asm__("data_008FAE4C");
extern Data_008FBC94 data_008FBC94 __asm__("data_008FBC94");
extern Data_008FBD1C data_008FBD1C __asm__("data_008FBD1C");
extern uint32_t data_00902028 __asm__("data_00902028");
extern Data_0090202C data_0090202C __asm__("data_0090202C");
extern Data_00902051 data_00902051 __asm__("data_00902051");
extern Data_00902090 data_00902090 __asm__("data_00902090");
extern Data_00904F94 data_00904F94 __asm__("data_00904F94");
extern uint32_t data_00905E24 __asm__("data_00905E24");
extern uint32_t data_00905E28 __asm__("data_00905E28");
extern uint32_t data_00905E2C __asm__("data_00905E2C");
extern NfsPtr data_00905E30 __asm__("data_00905E30");
extern NfsPtr data_00905E34 __asm__("data_00905E34");
extern Data_00905E38 data_00905E38 __asm__("data_00905E38");
extern NfsPtr data_00905EA0 __asm__("data_00905EA0");
extern NfsPtr data_00905EA4 __asm__("data_00905EA4");
extern NfsPtr data_00905EA8 __asm__("data_00905EA8");
extern NfsPtr data_00905EAC __asm__("data_00905EAC");
extern NfsPtr data_00905EB0 __asm__("data_00905EB0");
extern NfsPtr data_00905EB4 __asm__("data_00905EB4");
extern NfsPtr data_00905EB8 __asm__("data_00905EB8");
extern NfsPtr data_00905EBC __asm__("data_00905EBC");
extern NfsPtr data_00905EC0 __asm__("data_00905EC0");
extern NfsPtr data_00905EC4 __asm__("data_00905EC4");
extern NfsPtr data_00905EC8 __asm__("data_00905EC8");
extern NfsPtr data_00905ECC __asm__("data_00905ECC");
extern NfsPtr data_00905ED0 __asm__("data_00905ED0");
extern NfsPtr data_00905ED4 __asm__("data_00905ED4");
extern Data_00905ED8 data_00905ED8 __asm__("data_00905ED8");
extern Data_0090612C data_0090612C __asm__("data_0090612C");
extern Data_0090616C data_0090616C __asm__("data_0090616C");
extern Data_00906180 data_00906180 __asm__("data_00906180");
extern Data_00906194 data_00906194 __asm__("data_00906194");
extern Data_009061B0 data_009061B0 __asm__("data_009061B0");
extern NfsPtr data_0090D31C __asm__("data_0090D31C");
extern NfsPtr data_0090D324 __asm__("data_0090D324");
extern NfsPtr data_0090D328 __asm__("data_0090D328");
extern Bss_00919DC8 bss_00919DC8 __asm__("bss_00919DC8");
extern Bss_00919E00 bss_00919E00 __asm__("bss_00919E00");
extern Bss_0091A058 bss_0091A058 __asm__("bss_0091A058");
extern NfsPtr bss_0091C1A8 __asm__("bss_0091C1A8");
extern Bss_0091C1AC bss_0091C1AC __asm__("bss_0091C1AC");
extern Bss_0091C22C bss_0091C22C __asm__("bss_0091C22C");
extern Bss_0091C24C bss_0091C24C __asm__("bss_0091C24C");
extern Bss_0091C270 bss_0091C270 __asm__("bss_0091C270");
extern Bss_0091C2B0 bss_0091C2B0 __asm__("bss_0091C2B0");
extern Bss_0091C2B8 bss_0091C2B8 __asm__("bss_0091C2B8");
extern Bss_0091C2F8 bss_0091C2F8 __asm__("bss_0091C2F8");
extern Bss_0091C300 bss_0091C300 __asm__("bss_0091C300");
extern uint32_t bss_0091C340 __asm__("online_player_summary_image");
extern uint32_t bss_0091C344 __asm__("online_player_summary_roster_match");
extern Bss_0091C348 bss_0091C348 __asm__("online_player_summary_fields_08");
extern uint32_t bss_0091C358 __asm__("online_player_summary_field_18");
extern uint32_t bss_0091C35C __asm__("online_player_summary_field_1c");
extern Bss_0091C360 bss_0091C360 __asm__("online_player_summary_fields_20");
extern uint32_t bss_0091C368 __asm__("online_player_summary_field_28");
extern uint32_t bss_0091C36C __asm__("online_player_summary_field_2c");
extern uint32_t bss_0091C370 __asm__("online_player_summary_field_30");
extern Bss_0091C374 bss_0091C374 __asm__("online_player_summary_fields_34");
extern Bss_0091C37C bss_0091C37C __asm__("online_player_summary_fields_3c");
extern Bss_0091C388 bss_0091C388 __asm__("online_player_summary_fields_48");
extern Bss_0091C390 bss_0091C390 __asm__("online_player_summary_fields_50");
extern Bss_0091C9C0 bss_0091C9C0 __asm__("bss_0091C9C0");
extern Bss_0091CA00 bss_0091CA00 __asm__("bss_0091CA00");
extern NfsPtr bss_0091CA20 __asm__("bss_0091CA20");
extern uint32_t bss_0091CA24 __asm__("bss_0091CA24");
extern Bss_0091CA28 bss_0091CA28 __asm__("bss_0091CA28");
extern uint32_t bss_0091CA2C __asm__("bss_0091CA2C");
extern NfsPtr bss_0091CA30 __asm__("bss_0091CA30");
extern uint8_t bss_0091CA34 __asm__("bss_0091CA34");
extern Bss_0091CA35 bss_0091CA35 __asm__("bss_0091CA35");
extern uint32_t bss_0091CA38 __asm__("bss_0091CA38");
extern uint32_t bss_0091CA3C __asm__("bss_0091CA3C");
extern NfsPtr bss_0091CA40 __asm__("bss_0091CA40");
extern NfsPtr bss_0091CA44 __asm__("bss_0091CA44");
extern NfsPtr bss_0091CA48 __asm__("bss_0091CA48");
extern NfsPtr bss_0091CA50 __asm__("bss_0091CA50");
extern uint32_t bss_0091CA54 __asm__("bss_0091CA54");
extern uint32_t bss_0091CA5C __asm__("bss_0091CA5C");
extern uint8_t bss_0091CA64 __asm__("bss_0091CA64");
extern Bss_0091CA65 bss_0091CA65 __asm__("bss_0091CA65");
extern NfsPtr bss_0091CA68 __asm__("bss_0091CA68");
extern uint8_t bss_0091CA6C __asm__("bss_0091CA6C");
extern uint8_t bss_0091CA6D __asm__("bss_0091CA6D");
extern uint8_t bss_0091CA6E __asm__("bss_0091CA6E");
extern uint8_t bss_0091CA6F __asm__("bss_0091CA6F");
extern uint8_t bss_0091CA70 __asm__("bss_0091CA70");
extern Bss_0091CA71 bss_0091CA71 __asm__("bss_0091CA71");
extern NfsPtr bss_0091CA74 __asm__("bss_0091CA74");
extern NfsPtr bss_0091CA78 __asm__("bss_0091CA78");
extern Bss_0091CA7C bss_0091CA7C __asm__("bss_0091CA7C");
extern NfsPtr bss_0091CA80 __asm__("bss_0091CA80");
extern uint8_t bss_0091CA84 __asm__("bss_0091CA84");
extern uint8_t bss_0091CA85 __asm__("bss_0091CA85");
extern uint8_t bss_0091CA86 __asm__("bss_0091CA86");
extern uint8_t bss_0091CA87 __asm__("bss_0091CA87");
extern Bss_0091CA88 bss_0091CA88 __asm__("bss_0091CA88");
extern uint32_t bss_0091CA98 __asm__("bss_0091CA98");
extern Bss_0091CA9C bss_0091CA9C __asm__("bss_0091CA9C");
extern uint32_t bss_0091CAA0 __asm__("bss_0091CAA0");
extern uint32_t bss_0091CAA4 __asm__("bss_0091CAA4");
extern uint32_t bss_0091CAA8 __asm__("bss_0091CAA8");
extern Bss_0091CAAC bss_0091CAAC __asm__("bss_0091CAAC");
extern NfsPtr bss_0091CACC __asm__("bss_0091CACC");
extern NfsPtr bss_0091CAD4 __asm__("bss_0091CAD4");
extern NfsPtr bss_0091CAD8 __asm__("bss_0091CAD8");
extern NfsPtr bss_0091CAE0 __asm__("bss_0091CAE0");
extern Bss_0091CAE8 bss_0091CAE8 __asm__("bss_0091CAE8");
extern uint32_t bss_0091CB08 __asm__("bss_0091CB08");
extern Bss_0091CB0C bss_0091CB0C __asm__("bss_0091CB0C");
extern NfsPtr bss_0091CB18 __asm__("bss_0091CB18");
extern NfsPtr bss_0091CB1C __asm__("bss_0091CB1C");
extern Bss_0091CBA4 bss_0091CBA4 __asm__("bss_0091CBA4");
extern Bss_0091CBE0 bss_0091CBE0 __asm__("bss_0091CBE0");
extern Bss_0091CC14 bss_0091CC14 __asm__("bss_0091CC14");
extern uint32_t bss_0091CC24 __asm__("bss_0091CC24");
extern Bss_0091CC28 bss_0091CC28 __asm__("bss_0091CC28");
extern Bss_0091CC38 bss_0091CC38 __asm__("bss_0091CC38");
extern Bss_0091CC5C bss_0091CC5C __asm__("bss_0091CC5C");
extern uint32_t bss_0091CC80 __asm__("bss_0091CC80");
extern uint32_t bss_0091CCA8 __asm__("bss_0091CCA8");
extern uint32_t bss_0091CCAC __asm__("bss_0091CCAC");
extern uint32_t bss_0091CCB0 __asm__("bss_0091CCB0");
extern uint32_t bss_0091CCB4 __asm__("bss_0091CCB4");
extern uint32_t bss_0091CCB8 __asm__("bss_0091CCB8");
extern uint32_t bss_0091CCBC __asm__("bss_0091CCBC");
extern Bss_0091CF00 bss_0091CF00 __asm__("bss_0091CF00");
extern float bss_0091CF08 __asm__("bss_0091CF08");
extern NfsPtr bss_0091CF2C __asm__("bss_0091CF2C");
extern uint32_t bss_0091CF30 __asm__("bss_0091CF30");
extern uint32_t bss_0091CF34 __asm__("bss_0091CF34");
extern uint8_t bss_0091CF40 __asm__("bss_0091CF40");
extern Bss_0091CF41 bss_0091CF41 __asm__("bss_0091CF41");
extern uint32_t bss_0091CF44 __asm__("bss_0091CF44");
extern NfsPtr bss_0091CF48 __asm__("bss_0091CF48");
extern float bss_0091CF4C __asm__("bss_0091CF4C");
extern Bss_0091CF50 bss_0091CF50 __asm__("bss_0091CF50");
extern NfsPtr bss_0091CF54 __asm__("bss_0091CF54");
extern Bss_0091CF5C bss_0091CF5C __asm__("bss_0091CF5C");
extern NfsPtr bss_0091CF64 __asm__("bss_0091CF64");
extern NfsPtr bss_0091CF6C __asm__("bss_0091CF6C");
extern uint32_t bss_0091CF70 __asm__("bss_0091CF70");
extern NfsPtr bss_0091CF74 __asm__("bss_0091CF74");
extern uint32_t bss_0091CF78 __asm__("bss_0091CF78");
extern uint32_t bss_0091CF7C __asm__("bss_0091CF7C");
extern uint32_t bss_0091CF80 __asm__("bss_0091CF80");
extern NfsPtr bss_0091CF84 __asm__("bss_0091CF84");
extern Bss_0091CF88 bss_0091CF88 __asm__("bss_0091CF88");
extern uint32_t bss_0091CF98 __asm__("bss_0091CF98");
extern NfsPtr bss_0091CF9C __asm__("bss_0091CF9C");
extern NfsPtr bss_0091CFA0 __asm__("bss_0091CFA0");
extern NfsPtr bss_0091CFA4 __asm__("bss_0091CFA4");
extern NfsPtr bss_0091CFA8 __asm__("bss_0091CFA8");
extern NfsPtr bss_0091CFAC __asm__("bss_0091CFAC");
extern uint32_t bss_0091CFB0 __asm__("bss_0091CFB0");
extern uint32_t bss_0091CFB4 __asm__("bss_0091CFB4");
extern uint8_t bss_0091CFB8 __asm__("bss_0091CFB8");
extern Bss_0091CFB9 bss_0091CFB9 __asm__("bss_0091CFB9");
extern uint32_t bss_0091D218 __asm__("bss_0091D218");
extern NfsPtr bss_0091D21C __asm__("bss_0091D21C");
extern Bss_0091D220 bss_0091D220 __asm__("bss_0091D220");
extern uint8_t bss_0091D260 __asm__("bss_0091D260");
extern Bss_0091D261 bss_0091D261 __asm__("bss_0091D261");
extern Bss_0091D264 bss_0091D264 __asm__("bss_0091D264");
extern NfsPtr bss_0091D268 __asm__("bss_0091D268");
extern Bss_0091D26C bss_0091D26C __asm__("bss_0091D26C");
extern uint32_t bss_0091D3CC __asm__("bss_0091D3CC");
extern uint8_t bss_0091D3D0 __asm__("bss_0091D3D0");
extern uint8_t bss_0091D3D1 __asm__("bss_0091D3D1");
extern Bss_0091D3D2 bss_0091D3D2 __asm__("bss_0091D3D2");
extern uint32_t bss_0091D3D4 __asm__("bss_0091D3D4");
extern Bss_0091D484 bss_0091D484 __asm__("bss_0091D484");
extern Bss_0091D4A8 bss_0091D4A8 __asm__("bss_0091D4A8");
extern uint32_t bss_0091D8D0 __asm__("bss_0091D8D0");
extern Bss_0091D8D8 bss_0091D8D8 __asm__("bss_0091D8D8");
extern Bss_0091D8EC bss_0091D8EC __asm__("bss_0091D8EC");
extern uint32_t bss_0091D8FC __asm__("bss_0091D8FC");
extern Bss_0091D904 bss_0091D904 __asm__("bss_0091D904");
extern float bss_0091D90C __asm__("bss_0091D90C");
extern uint32_t bss_0091D910 __asm__("bss_0091D910");
extern Bss_0091D914 bss_0091D914 __asm__("bss_0091D914");
extern uint32_t bss_0091DCF4 __asm__("bss_0091DCF4");
extern uint32_t bss_0091DCF8 __asm__("bss_0091DCF8");
extern NfsPtr bss_0091DCFC __asm__("bss_0091DCFC");
extern uint32_t bss_0091DD00 __asm__("bss_0091DD00");
extern NfsPtr bss_0091DD04 __asm__("bss_0091DD04");
extern NfsPtr bss_0091DD08 __asm__("bss_0091DD08");
extern Bss_0091DD0C bss_0091DD0C __asm__("bss_0091DD0C");
extern Bss_0091DD1C bss_0091DD1C __asm__("bss_0091DD1C");
extern Bss_0091DD2C bss_0091DD2C __asm__("bss_0091DD2C");
extern Bss_0091DD3C bss_0091DD3C __asm__("bss_0091DD3C");
extern uint32_t bss_0091F420 __asm__("bss_0091F420");
extern uint32_t bss_0091F424 __asm__("bss_0091F424");
extern uint32_t bss_0091F42C __asm__("bss_0091F42C");
extern uint32_t bss_009257F8 __asm__("bss_009257F8");
extern Bss_0092609C bss_0092609C __asm__("bss_0092609C");
extern Bss_009260B8 bss_009260B8 __asm__("bss_009260B8");
extern Bss_0092612C bss_0092612C __asm__("bss_0092612C");
extern uint32_t bss_00938368 __asm__("bss_00938368");
extern uint32_t bss_0093836C __asm__("bss_0093836C");
extern uint32_t bss_00938370 __asm__("bss_00938370");
extern uint32_t bss_00938374 __asm__("bss_00938374");
extern uint32_t bss_00938378 __asm__("bss_00938378");
extern uint32_t bss_0093837C __asm__("bss_0093837C");
extern uint32_t bss_00938380 __asm__("bss_00938380");
extern uint32_t bss_00938384 __asm__("bss_00938384");
extern uint32_t bss_00938388 __asm__("bss_00938388");
extern uint32_t bss_0093838C __asm__("bss_0093838C");
extern uint32_t bss_00938390 __asm__("bss_00938390");
extern uint32_t bss_00938394 __asm__("bss_00938394");
extern uint32_t bss_00938398 __asm__("bss_00938398");
extern uint32_t bss_0093DBF0 __asm__("bss_0093DBF0");
extern uint32_t bss_0093DBF4 __asm__("bss_0093DBF4");
extern uint32_t bss_0093DBF8 __asm__("bss_0093DBF8");
extern uint32_t bss_0093DBFC __asm__("bss_0093DBFC");
extern Bss_0093DC00 bss_0093DC00 __asm__("bss_0093DC00");
extern Bss_0093DD0C bss_0093DD0C __asm__("bss_0093DD0C");
extern uint32_t bss_0093DE10 __asm__("bss_0093DE10");
extern uint32_t bss_0093DE14 __asm__("bss_0093DE14");
extern uint32_t bss_0093DE18 __asm__("bss_0093DE18");
extern uint32_t bss_0093DE1C __asm__("bss_0093DE1C");
extern Group_00982974 group_00982974 __asm__("group_00982974");
extern Bss_00982974 bss_00982974 __asm__("bss_00982974");
extern Bss_00982988 bss_00982988 __asm__("bss_00982988");
extern uint32_t bss_00982A00 __asm__("bss_00982A00");
extern uint32_t bss_00982A04 __asm__("bss_00982A04");
extern uint32_t bss_00982A08 __asm__("bss_00982A08");
extern uint32_t bss_00982A0C __asm__("bss_00982A0C");
extern uint32_t bss_00982A10 __asm__("bss_00982A10");
extern uint8_t bss_00982C30 __asm__("bss_00982C30");
extern Bss_00982C31 bss_00982C31 __asm__("bss_00982C31");
extern Bss_00982C48 bss_00982C48 __asm__("bss_00982C48");
extern uint8_t bss_00982C50 __asm__("bss_00982C50");
extern Bss_00982C51 bss_00982C51 __asm__("bss_00982C51");
extern float bss_00982C98 __asm__("bss_00982C98");
extern float bss_00982C9C __asm__("bss_00982C9C");
extern uint32_t bss_00982CCC __asm__("bss_00982CCC");
extern uint32_t bss_00982D20 __asm__("bss_00982D20");
extern uint32_t bss_009883C8 __asm__("bss_009883C8");
extern uint32_t bss_009883CC __asm__("bss_009883CC");
extern uint32_t bss_009883D0 __asm__("bss_009883D0");
extern uint32_t bss_009883D4 __asm__("bss_009883D4");
extern uint32_t bss_009883D8 __asm__("bss_009883D8");
extern uint32_t bss_009883DC __asm__("bss_009883DC");
extern uint32_t bss_009883E0 __asm__("bss_009883E0");
extern uint32_t bss_009883E4 __asm__("bss_009883E4");
extern uint32_t bss_009883E8 __asm__("bss_009883E8");
extern uint32_t bss_009883EC __asm__("bss_009883EC");
extern uint32_t bss_009883F0 __asm__("bss_009883F0");
extern uint32_t bss_009883F4 __asm__("bss_009883F4");
extern uint32_t bss_009883F8 __asm__("bss_009883F8");
extern uint32_t bss_009883FC __asm__("bss_009883FC");
extern uint32_t bss_00988400 __asm__("bss_00988400");
extern uint32_t bss_00988404 __asm__("bss_00988404");
extern uint32_t bss_00988408 __asm__("bss_00988408");
extern uint32_t bss_0098840C __asm__("bss_0098840C");
extern uint32_t bss_00988410 __asm__("bss_00988410");
extern uint32_t bss_00988414 __asm__("bss_00988414");
extern uint32_t bss_00988418 __asm__("bss_00988418");
extern uint32_t bss_0098841C __asm__("bss_0098841C");
extern uint32_t bss_00988420 __asm__("bss_00988420");
extern uint32_t bss_00988424 __asm__("bss_00988424");
extern uint32_t bss_00988428 __asm__("bss_00988428");
extern uint32_t bss_0098842C __asm__("bss_0098842C");
extern uint32_t bss_00988430 __asm__("bss_00988430");
extern uint32_t bss_00988434 __asm__("bss_00988434");
extern uint32_t bss_00988438 __asm__("bss_00988438");
extern Bss_009B0A84 bss_009B0A84 __asm__("bss_009B0A84");
extern Bss_009B4C08 bss_009B4C08 __asm__("bss_009B4C08");
extern uint32_t bss_009B5580 __asm__("bss_009B5580");
extern Bss_009B92B0 bss_009B92B0 __asm__("bss_009B92B0");
extern uint32_t bss_009B93E0 __asm__("bss_009B93E0");
extern Bss_009B9418 bss_009B9418 __asm__("bss_009B9418");
extern uint32_t bss_009B941C __asm__("bss_009B941C");
extern NfsPtr bss_009B9420 __asm__("bss_009B9420");
extern NfsPtr bss_009B9424 __asm__("bss_009B9424");
extern NfsPtr bss_009B9428 __asm__("bss_009B9428");
extern NfsPtr bss_009B942C __asm__("bss_009B942C");
extern uint32_t bss_009B9430 __asm__("bss_009B9430");
extern uint32_t bss_009B9434 __asm__("bss_009B9434");
extern Bss_009B9438 bss_009B9438 __asm__("bss_009B9438");
extern Bss_009B9E3C bss_009B9E3C __asm__("bss_009B9E3C");
extern Bss_009B9E48 bss_009B9E48 __asm__("bss_009B9E48");
extern uint32_t bss_009B9E58 __asm__("bss_009B9E58");
extern uint8_t bss_009B9E5C __asm__("bss_009B9E5C");
extern Bss_009B9E5D bss_009B9E5D __asm__("bss_009B9E5D");
extern uint32_t bss_009B9E60 __asm__("bss_009B9E60");
extern uint32_t bss_009B9E68 __asm__("bss_009B9E68");
extern uint32_t bss_009B9E70 __asm__("bss_009B9E70");
extern Bss_009B9E74 bss_009B9E74 __asm__("bss_009B9E74");
extern uint8_t bss_009B9E78 __asm__("bss_009B9E78");
extern uint8_t bss_009B9E79 __asm__("bss_009B9E79");
extern uint8_t bss_009B9E7A __asm__("bss_009B9E7A");
extern uint8_t bss_009B9E7B __asm__("bss_009B9E7B");
extern uint32_t bss_009B9E80 __asm__("bss_009B9E80");
extern uint32_t bss_009B9E84 __asm__("bss_009B9E84");
extern uint32_t bss_009B9E88 __asm__("bss_009B9E88");
extern uint8_t bss_009B9E8C __asm__("bss_009B9E8C");
extern Bss_009B9E8D bss_009B9E8D __asm__("bss_009B9E8D");
extern uint8_t bss_009B9EB0 __asm__("bss_009B9EB0");
extern Bss_009B9EB1 bss_009B9EB1 __asm__("bss_009B9EB1");
extern Bss_009B9EB8 bss_009B9EB8 __asm__("bss_009B9EB8");
extern Bss_009BA088 bss_009BA088 __asm__("bss_009BA088");
extern float bss_009BA398 __asm__("bss_009BA398");
extern float bss_009BA39C __asm__("bss_009BA39C");
extern Bss_009BA3A0 bss_009BA3A0 __asm__("bss_009BA3A0");
extern Bss_009BA9D0 bss_009BA9D0 __asm__("bss_009BA9D0");

// The same objects as bytes, for NFS_AT: an address of the object and
// nothing said of its type, as the address was before it had a name.
// A file names an object one way or the other, never both: two
// declarations of one symbol are two objects to GCC.
namespace raw {
extern unsigned char rdata_0089424C[] __asm__("rdata_0089424C");
extern unsigned char rdata_008942D8[] __asm__("rdata_008942D8");
extern unsigned char rdata_00899E64[] __asm__("rdata_00899E64");
extern unsigned char rdata_00899E68[] __asm__("rdata_00899E68");
extern unsigned char rdata_00899E70[] __asm__("rdata_00899E70");
extern unsigned char rdata_0089A250[] __asm__("rdata_0089A250");
extern unsigned char rdata_0089A354[] __asm__("rdata_0089A354");
extern unsigned char rdata_0089A358[] __asm__("rdata_0089A358");
extern unsigned char rdata_0089A35C[] __asm__("rdata_0089A35C");
extern unsigned char rdata_0089A360[] __asm__("rdata_0089A360");
extern unsigned char rdata_0089A490[] __asm__("rdata_0089A490");
extern unsigned char rdata_0089A498[] __asm__("rdata_0089A498");
extern unsigned char rdata_0089A4A8[] __asm__("rdata_0089A4A8");
extern unsigned char rdata_0089A4D0[] __asm__("rdata_0089A4D0");
extern unsigned char rdata_0089A65C[] __asm__("rdata_0089A65C");
extern unsigned char rdata_0089A678[] __asm__("rdata_0089A678");
extern unsigned char rdata_0089A690[] __asm__("rdata_0089A690");
extern unsigned char rdata_0089A6A4[] __asm__("rdata_0089A6A4");
extern unsigned char rdata_0089A6C0[] __asm__("rdata_0089A6C0");
extern unsigned char rdata_0089A6D8[] __asm__("rdata_0089A6D8");
extern unsigned char rdata_0089A6F0[] __asm__("rdata_0089A6F0");
extern unsigned char rdata_0089A708[] __asm__("rdata_0089A708");
extern unsigned char rdata_0089A71C[] __asm__("rdata_0089A71C");
extern unsigned char rdata_0089A730[] __asm__("rdata_0089A730");
extern unsigned char rdata_0089A744[] __asm__("rdata_0089A744");
extern unsigned char rdata_0089A75C[] __asm__("rdata_0089A75C");
extern unsigned char rdata_0089A770[] __asm__("rdata_0089A770");
extern unsigned char rdata_0089A784[] __asm__("rdata_0089A784");
extern unsigned char rdata_0089A794[] __asm__("rdata_0089A794");
extern unsigned char rdata_0089AA10[] __asm__("rdata_0089AA10");
extern unsigned char rdata_0089AAF0[] __asm__("rdata_0089AAF0");
extern unsigned char rdata_0089AAF8[] __asm__("rdata_0089AAF8");
extern unsigned char rdata_0089AB04[] __asm__("rdata_0089AB04");
extern unsigned char rdata_0089AB10[] __asm__("rdata_0089AB10");
extern unsigned char rdata_0089AB1C[] __asm__("rdata_0089AB1C");
extern unsigned char rdata_0089AB28[] __asm__("rdata_0089AB28");
extern unsigned char rdata_0089AB34[] __asm__("rdata_0089AB34");
extern unsigned char rdata_0089AB40[] __asm__("rdata_0089AB40");
extern unsigned char rdata_0089AB4C[] __asm__("rdata_0089AB4C");
extern unsigned char rdata_0089AB58[] __asm__("rdata_0089AB58");
extern unsigned char rdata_0089AB60[] __asm__("rdata_0089AB60");
extern unsigned char rdata_0089AB6C[] __asm__("rdata_0089AB6C");
extern unsigned char rdata_0089AB78[] __asm__("rdata_0089AB78");
extern unsigned char rdata_0089AB84[] __asm__("rdata_0089AB84");
extern unsigned char rdata_0089AB90[] __asm__("rdata_0089AB90");
extern unsigned char rdata_0089AB9C[] __asm__("rdata_0089AB9C");
extern unsigned char rdata_0089ABA8[] __asm__("rdata_0089ABA8");
extern unsigned char rdata_0089ABB4[] __asm__("rdata_0089ABB4");
extern unsigned char rdata_0089ABC0[] __asm__("rdata_0089ABC0");
extern unsigned char rdata_0089ABCC[] __asm__("rdata_0089ABCC");
extern unsigned char rdata_0089ABD4[] __asm__("rdata_0089ABD4");
extern unsigned char rdata_0089ABE4[] __asm__("rdata_0089ABE4");
extern unsigned char rdata_0089ABEC[] __asm__("rdata_0089ABEC");
extern unsigned char rdata_0089ABF4[] __asm__("rdata_0089ABF4");
extern unsigned char rdata_0089ABFC[] __asm__("rdata_0089ABFC");
extern unsigned char rdata_0089AC04[] __asm__("rdata_0089AC04");
extern unsigned char rdata_0089AC0C[] __asm__("rdata_0089AC0C");
extern unsigned char rdata_0089AC14[] __asm__("rdata_0089AC14");
extern unsigned char rdata_0089AC1C[] __asm__("rdata_0089AC1C");
extern unsigned char rdata_0089AC24[] __asm__("rdata_0089AC24");
extern unsigned char rdata_0089AC2C[] __asm__("rdata_0089AC2C");
extern unsigned char rdata_0089AC34[] __asm__("rdata_0089AC34");
extern unsigned char rdata_0089AC3C[] __asm__("rdata_0089AC3C");
extern unsigned char rdata_0089AC44[] __asm__("rdata_0089AC44");
extern unsigned char rdata_0089AC50[] __asm__("rdata_0089AC50");
extern unsigned char rdata_0089AC5C[] __asm__("rdata_0089AC5C");
extern unsigned char rdata_0089AC68[] __asm__("rdata_0089AC68");
extern unsigned char rdata_0089AC74[] __asm__("rdata_0089AC74");
extern unsigned char rdata_0089AC88[] __asm__("rdata_0089AC88");
extern unsigned char rdata_0089AC9C[] __asm__("rdata_0089AC9C");
extern unsigned char rdata_0089ACB0[] __asm__("rdata_0089ACB0");
extern unsigned char rdata_0089ACC0[] __asm__("rdata_0089ACC0");
extern unsigned char rdata_0089ACD0[] __asm__("rdata_0089ACD0");
extern unsigned char rdata_0089ACE0[] __asm__("rdata_0089ACE0");
extern unsigned char rdata_0089ACF0[] __asm__("rdata_0089ACF0");
extern unsigned char rdata_0089AD00[] __asm__("rdata_0089AD00");
extern unsigned char rdata_0089AD10[] __asm__("rdata_0089AD10");
extern unsigned char rdata_0089AD1C[] __asm__("rdata_0089AD1C");
extern unsigned char rdata_0089AD28[] __asm__("rdata_0089AD28");
extern unsigned char rdata_0089AD38[] __asm__("rdata_0089AD38");
extern unsigned char rdata_0089AD44[] __asm__("rdata_0089AD44");
extern unsigned char rdata_0089AD50[] __asm__("rdata_0089AD50");
extern unsigned char rdata_0089AD5C[] __asm__("rdata_0089AD5C");
extern unsigned char rdata_0089AD68[] __asm__("rdata_0089AD68");
extern unsigned char rdata_0089AD78[] __asm__("rdata_0089AD78");
extern unsigned char rdata_0089AD88[] __asm__("rdata_0089AD88");
extern unsigned char rdata_0089AD98[] __asm__("rdata_0089AD98");
extern unsigned char rdata_0089ADA8[] __asm__("rdata_0089ADA8");
extern unsigned char rdata_0089ADB8[] __asm__("rdata_0089ADB8");
extern unsigned char rdata_0089ADC8[] __asm__("rdata_0089ADC8");
extern unsigned char rdata_0089ADD8[] __asm__("rdata_0089ADD8");
extern unsigned char rdata_0089ADE8[] __asm__("rdata_0089ADE8");
extern unsigned char rdata_0089ADF4[] __asm__("rdata_0089ADF4");
extern unsigned char rdata_0089AE00[] __asm__("rdata_0089AE00");
extern unsigned char rdata_0089AE0C[] __asm__("rdata_0089AE0C");
extern unsigned char rdata_0089AE38[] __asm__("rdata_0089AE38");
extern unsigned char rdata_0089AE54[] __asm__("rdata_0089AE54");
extern unsigned char rdata_0089AE64[] __asm__("rdata_0089AE64");
extern unsigned char rdata_0089AE78[] __asm__("rdata_0089AE78");
extern unsigned char rdata_0089AE8C[] __asm__("rdata_0089AE8C");
extern unsigned char rdata_0089AEA4[] __asm__("rdata_0089AEA4");
extern unsigned char rdata_0089AEC4[] __asm__("rdata_0089AEC4");
extern unsigned char rdata_0089AEDC[] __asm__("rdata_0089AEDC");
extern unsigned char rdata_0089AEF4[] __asm__("rdata_0089AEF4");
extern unsigned char rdata_0089AF0C[] __asm__("rdata_0089AF0C");
extern unsigned char rdata_0089AF20[] __asm__("rdata_0089AF20");
extern unsigned char rdata_0089AF30[] __asm__("rdata_0089AF30");
extern unsigned char rdata_0089AF44[] __asm__("rdata_0089AF44");
extern unsigned char rdata_0089AF58[] __asm__("rdata_0089AF58");
extern unsigned char rdata_0089AF6C[] __asm__("rdata_0089AF6C");
extern unsigned char rdata_0089AF84[] __asm__("rdata_0089AF84");
extern unsigned char rdata_0089AFA4[] __asm__("rdata_0089AFA4");
extern unsigned char rdata_0089AFBC[] __asm__("rdata_0089AFBC");
extern unsigned char rdata_0089AFC8[] __asm__("rdata_0089AFC8");
extern unsigned char rdata_0089AFE4[] __asm__("rdata_0089AFE4");
extern unsigned char rdata_0089AFFC[] __asm__("rdata_0089AFFC");
extern unsigned char rdata_0089B044[] __asm__("rdata_0089B044");
extern unsigned char rdata_0089B054[] __asm__("rdata_0089B054");
extern unsigned char rdata_0089B058[] __asm__("rdata_0089B058");
extern unsigned char rdata_0089B05C[] __asm__("rdata_0089B05C");
extern unsigned char rdata_0089B06C[] __asm__("rdata_0089B06C");
extern unsigned char rdata_0089B070[] __asm__("rdata_0089B070");
extern unsigned char rdata_0089B0D0[] __asm__("rdata_0089B0D0");
extern unsigned char rdata_0089B0E0[] __asm__("rdata_0089B0E0");
extern unsigned char rdata_0089B0F4[] __asm__("rdata_0089B0F4");
extern unsigned char rdata_0089B128[] __asm__("rdata_0089B128");
extern unsigned char rdata_0089B148[] __asm__("rdata_0089B148");
extern unsigned char rdata_0089B154[] __asm__("rdata_0089B154");
extern unsigned char rdata_0089B168[] __asm__("rdata_0089B168");
extern unsigned char rdata_0089B188[] __asm__("rdata_0089B188");
extern unsigned char rdata_0089B198[] __asm__("rdata_0089B198");
extern unsigned char rdata_0089B1AC[] __asm__("rdata_0089B1AC");
extern unsigned char rdata_0089B1BC[] __asm__("rdata_0089B1BC");
extern unsigned char rdata_0089B1D0[] __asm__("rdata_0089B1D0");
extern unsigned char rdata_0089B1DC[] __asm__("rdata_0089B1DC");
extern unsigned char rdata_0089B1F0[] __asm__("rdata_0089B1F0");
extern unsigned char rdata_0089B1FC[] __asm__("rdata_0089B1FC");
extern unsigned char rdata_0089B208[] __asm__("rdata_0089B208");
extern unsigned char rdata_0089B230[] __asm__("rdata_0089B230");
extern unsigned char rdata_0089B2AC[] __asm__("rdata_0089B2AC");
extern unsigned char rdata_0089B2C8[] __asm__("rdata_0089B2C8");
extern unsigned char rdata_0089B2D8[] __asm__("rdata_0089B2D8");
extern unsigned char rdata_0089B2E4[] __asm__("rdata_0089B2E4");
extern unsigned char rdata_0089B2F8[] __asm__("rdata_0089B2F8");
extern unsigned char rdata_0089B304[] __asm__("rdata_0089B304");
extern unsigned char rdata_0089B310[] __asm__("rdata_0089B310");
extern unsigned char rdata_0089B32C[] __asm__("rdata_0089B32C");
extern unsigned char rdata_0089B370[] __asm__("rdata_0089B370");
extern unsigned char rdata_0089B438[] __asm__("rdata_0089B438");
extern unsigned char rdata_0089B4B8[] __asm__("rdata_0089B4B8");
extern unsigned char rdata_0089B4D8[] __asm__("rdata_0089B4D8");
extern unsigned char rdata_0089B4F8[] __asm__("rdata_0089B4F8");
extern unsigned char rdata_0089B52C[] __asm__("rdata_0089B52C");
extern unsigned char rdata_0089B558[] __asm__("rdata_0089B558");
extern unsigned char rdata_0089B580[] __asm__("rdata_0089B580");
extern unsigned char rdata_0089B5A4[] __asm__("rdata_0089B5A4");
extern unsigned char rdata_0089B5AC[] __asm__("rdata_0089B5AC");
extern unsigned char rdata_0089B5B4[] __asm__("rdata_0089B5B4");
extern unsigned char rdata_0089B5BC[] __asm__("rdata_0089B5BC");
extern unsigned char rdata_0089B5C4[] __asm__("rdata_0089B5C4");
extern unsigned char rdata_0089B5D8[] __asm__("rdata_0089B5D8");
extern unsigned char rdata_0089B5E4[] __asm__("rdata_0089B5E4");
extern unsigned char rdata_0089B5FC[] __asm__("rdata_0089B5FC");
extern unsigned char rdata_0089B608[] __asm__("rdata_0089B608");
extern unsigned char rdata_0089B61C[] __asm__("rdata_0089B61C");
extern unsigned char rdata_0089B660[] __asm__("rdata_0089B660");
extern unsigned char rdata_0089B6A8[] __asm__("rdata_0089B6A8");
extern unsigned char rdata_0089B6E0[] __asm__("rdata_0089B6E0");
extern unsigned char rdata_0089B6F8[] __asm__("rdata_0089B6F8");
extern unsigned char rdata_0089B708[] __asm__("rdata_0089B708");
extern unsigned char rdata_0089B714[] __asm__("rdata_0089B714");
extern unsigned char rdata_0089B720[] __asm__("rdata_0089B720");
extern unsigned char rdata_0089B72C[] __asm__("rdata_0089B72C");
extern unsigned char rdata_0089B740[] __asm__("rdata_0089B740");
extern unsigned char rdata_0089B74C[] __asm__("rdata_0089B74C");
extern unsigned char rdata_0089B758[] __asm__("rdata_0089B758");
extern unsigned char rdata_0089B760[] __asm__("rdata_0089B760");
extern unsigned char rdata_0089B778[] __asm__("rdata_0089B778");
extern unsigned char rdata_0089B788[] __asm__("rdata_0089B788");
extern unsigned char rdata_0089B798[] __asm__("rdata_0089B798");
extern unsigned char rdata_0089B7A0[] __asm__("rdata_0089B7A0");
extern unsigned char rdata_0089B810[] __asm__("rdata_0089B810");
extern unsigned char rdata_0089B81C[] __asm__("rdata_0089B81C");
extern unsigned char rdata_0089B838[] __asm__("rdata_0089B838");
extern unsigned char rdata_0089B854[] __asm__("rdata_0089B854");
extern unsigned char rdata_0089B868[] __asm__("rdata_0089B868");
extern unsigned char rdata_0089B86C[] __asm__("rdata_0089B86C");
extern unsigned char rdata_0089B880[] __asm__("rdata_0089B880");
extern unsigned char rdata_0089B890[] __asm__("rdata_0089B890");
extern unsigned char rdata_0089C294[] __asm__("rdata_0089C294");
extern unsigned char rdata_0089C2D4[] __asm__("rdata_0089C2D4");
extern unsigned char rdata_0089C308[] __asm__("rdata_0089C308");
extern unsigned char rdata_0089C320[] __asm__("rdata_0089C320");
extern unsigned char rdata_0089C32C[] __asm__("rdata_0089C32C");
extern unsigned char rdata_0089C334[] __asm__("rdata_0089C334");
extern unsigned char rdata_0089C3A4[] __asm__("rdata_0089C3A4");
extern unsigned char rdata_0089C3CC[] __asm__("rdata_0089C3CC");
extern unsigned char rdata_0089C3E4[] __asm__("rdata_0089C3E4");
extern unsigned char rdata_0089C3F8[] __asm__("rdata_0089C3F8");
extern unsigned char rdata_0089C408[] __asm__("rdata_0089C408");
extern unsigned char rdata_0089C40C[] __asm__("rdata_0089C40C");
extern unsigned char rdata_0089C428[] __asm__("rdata_0089C428");
extern unsigned char rdata_0089C480[] __asm__("rdata_0089C480");
extern unsigned char rdata_0089C4C4[] __asm__("rdata_0089C4C4");
extern unsigned char rdata_0089C4FC[] __asm__("rdata_0089C4FC");
extern unsigned char rdata_0089C520[] __asm__("rdata_0089C520");
extern unsigned char rdata_0089C598[] __asm__("rdata_0089C598");
extern unsigned char rdata_0089C5CC[] __asm__("rdata_0089C5CC");
extern unsigned char rdata_0089C5F4[] __asm__("rdata_0089C5F4");
extern unsigned char rdata_0089C69C[] __asm__("rdata_0089C69C");
extern unsigned char rdata_0089C6A4[] __asm__("rdata_0089C6A4");
extern unsigned char rdata_0089C76C[] __asm__("rdata_0089C76C");
extern unsigned char rdata_0089C84C[] __asm__("rdata_0089C84C");
extern unsigned char rdata_0089C858[] __asm__("rdata_0089C858");
extern unsigned char rdata_0089C8E0[] __asm__("rdata_0089C8E0");
extern unsigned char rdata_0089C9A4[] __asm__("rdata_0089C9A4");
extern unsigned char rdata_0089C9EC[] __asm__("rdata_0089C9EC");
extern unsigned char rdata_0089CA38[] __asm__("rdata_0089CA38");
extern unsigned char rdata_0089CA70[] __asm__("rdata_0089CA70");
extern unsigned char rdata_0089CA9C[] __asm__("rdata_0089CA9C");
extern unsigned char rdata_0089CAA0[] __asm__("rdata_0089CAA0");
extern unsigned char rdata_0089CBF0[] __asm__("rdata_0089CBF0");
extern unsigned char rdata_0089CC18[] __asm__("rdata_0089CC18");
extern unsigned char rdata_0089CC28[] __asm__("rdata_0089CC28");
extern unsigned char rdata_0089CC40[] __asm__("rdata_0089CC40");
extern unsigned char rdata_0089CC5C[] __asm__("rdata_0089CC5C");
extern unsigned char rdata_0089CC68[] __asm__("rdata_0089CC68");
extern unsigned char rdata_0089CC78[] __asm__("rdata_0089CC78");
extern unsigned char rdata_0089CCA0[] __asm__("rdata_0089CCA0");
extern unsigned char rdata_0089CCB8[] __asm__("rdata_0089CCB8");
extern unsigned char rdata_0089CCE0[] __asm__("rdata_0089CCE0");
extern unsigned char rdata_0089CD24[] __asm__("rdata_0089CD24");
extern unsigned char rdata_0089CD49[] __asm__("rdata_0089CD49");
extern unsigned char rdata_0089CD50[] __asm__("rdata_0089CD50");
extern unsigned char rdata_0089CD58[] __asm__("rdata_0089CD58");
extern unsigned char rdata_0089CD6C[] __asm__("rdata_0089CD6C");
extern unsigned char rdata_0089CDC8[] __asm__("rdata_0089CDC8");
extern unsigned char rdata_0089CDE0[] __asm__("rdata_0089CDE0");
extern unsigned char rdata_0089CE1C[] __asm__("rdata_0089CE1C");
extern unsigned char rdata_0089CE30[] __asm__("rdata_0089CE30");
extern unsigned char rdata_0089CE44[] __asm__("rdata_0089CE44");
extern unsigned char rdata_0089CE50[] __asm__("rdata_0089CE50");
extern unsigned char rdata_0089CE68[] __asm__("rdata_0089CE68");
extern unsigned char rdata_0089CE80[] __asm__("rdata_0089CE80");
extern unsigned char rdata_0089CE88[] __asm__("rdata_0089CE88");
extern unsigned char rdata_0089CEA0[] __asm__("rdata_0089CEA0");
extern unsigned char rdata_0089CEB8[] __asm__("rdata_0089CEB8");
extern unsigned char rdata_0089CED0[] __asm__("rdata_0089CED0");
extern unsigned char rdata_0089CEF4[] __asm__("rdata_0089CEF4");
extern unsigned char rdata_0089CF60[] __asm__("rdata_0089CF60");
extern unsigned char rdata_0089D204[] __asm__("rdata_0089D204");
extern unsigned char rdata_0089D250[] __asm__("rdata_0089D250");
extern unsigned char rdata_0089D260[] __asm__("rdata_0089D260");
extern unsigned char rdata_0089D26C[] __asm__("rdata_0089D26C");
extern unsigned char rdata_0089D27C[] __asm__("rdata_0089D27C");
extern unsigned char rdata_0089D288[] __asm__("rdata_0089D288");
extern unsigned char rdata_0089D33C[] __asm__("rdata_0089D33C");
extern unsigned char rdata_0089D344[] __asm__("rdata_0089D344");
extern unsigned char rdata_0089D368[] __asm__("rdata_0089D368");
extern unsigned char rdata_0089D370[] __asm__("rdata_0089D370");
extern unsigned char rdata_0089D384[] __asm__("rdata_0089D384");
extern unsigned char rdata_0089D398[] __asm__("rdata_0089D398");
extern unsigned char rdata_0089D3A0[] __asm__("rdata_0089D3A0");
extern unsigned char rdata_0089D3B8[] __asm__("rdata_0089D3B8");
extern unsigned char rdata_0089D3C8[] __asm__("rdata_0089D3C8");
extern unsigned char rdata_0089D3D8[] __asm__("rdata_0089D3D8");
extern unsigned char rdata_0089D3E8[] __asm__("rdata_0089D3E8");
extern unsigned char rdata_0089D3F8[] __asm__("rdata_0089D3F8");
extern unsigned char rdata_0089D408[] __asm__("rdata_0089D408");
extern unsigned char rdata_0089D464[] __asm__("rdata_0089D464");
extern unsigned char rdata_0089D470[] __asm__("rdata_0089D470");
extern unsigned char rdata_0089D47C[] __asm__("rdata_0089D47C");
extern unsigned char rdata_0089D488[] __asm__("rdata_0089D488");
extern unsigned char rdata_0089D494[] __asm__("rdata_0089D494");
extern unsigned char rdata_0089D4A0[] __asm__("rdata_0089D4A0");
extern unsigned char rdata_0089D4AC[] __asm__("rdata_0089D4AC");
extern unsigned char rdata_0089D4CC[] __asm__("rdata_0089D4CC");
extern unsigned char rdata_0089D4D8[] __asm__("rdata_0089D4D8");
extern unsigned char rdata_0089D4E8[] __asm__("rdata_0089D4E8");
extern unsigned char rdata_0089D4F8[] __asm__("rdata_0089D4F8");
extern unsigned char rdata_0089D510[] __asm__("rdata_0089D510");
extern unsigned char rdata_0089D520[] __asm__("rdata_0089D520");
extern unsigned char rdata_0089D534[] __asm__("rdata_0089D534");
extern unsigned char rdata_0089D544[] __asm__("rdata_0089D544");
extern unsigned char rdata_0089D568[] __asm__("rdata_0089D568");
extern unsigned char rdata_0089D584[] __asm__("rdata_0089D584");
extern unsigned char rdata_0089D6E8[] __asm__("rdata_0089D6E8");
extern unsigned char rdata_0089D6F0[] __asm__("rdata_0089D6F0");
extern unsigned char rdata_0089D70C[] __asm__("rdata_0089D70C");
extern unsigned char rdata_0089D728[] __asm__("rdata_0089D728");
extern unsigned char rdata_0089D768[] __asm__("rdata_0089D768");
extern unsigned char rdata_0089D7C4[] __asm__("rdata_0089D7C4");
extern unsigned char rdata_0089D7D0[] __asm__("rdata_0089D7D0");
extern unsigned char rdata_0089D7E4[] __asm__("rdata_0089D7E4");
extern unsigned char rdata_0089D7EC[] __asm__("rdata_0089D7EC");
extern unsigned char rdata_0089D7FC[] __asm__("rdata_0089D7FC");
extern unsigned char rdata_0089D80C[] __asm__("rdata_0089D80C");
extern unsigned char rdata_0089D82C[] __asm__("rdata_0089D82C");
extern unsigned char rdata_0089D848[] __asm__("rdata_0089D848");
extern unsigned char rdata_0089D864[] __asm__("rdata_0089D864");
extern unsigned char rdata_0089D880[] __asm__("rdata_0089D880");
extern unsigned char rdata_0089D890[] __asm__("rdata_0089D890");
extern unsigned char rdata_0089D89C[] __asm__("rdata_0089D89C");
extern unsigned char rdata_0089D8A4[] __asm__("rdata_0089D8A4");
extern unsigned char rdata_0089D8B0[] __asm__("rdata_0089D8B0");
extern unsigned char rdata_0089D8C0[] __asm__("rdata_0089D8C0");
extern unsigned char rdata_0089D8E8[] __asm__("rdata_0089D8E8");
extern unsigned char rdata_0089D8F8[] __asm__("rdata_0089D8F8");
extern unsigned char rdata_0089D924[] __asm__("rdata_0089D924");
extern unsigned char rdata_0089D938[] __asm__("rdata_0089D938");
extern unsigned char rdata_0089D94C[] __asm__("rdata_0089D94C");
extern unsigned char rdata_0089D960[] __asm__("rdata_0089D960");
extern unsigned char rdata_0089D970[] __asm__("rdata_0089D970");
extern unsigned char rdata_0089D984[] __asm__("rdata_0089D984");
extern unsigned char rdata_0089D9A8[] __asm__("rdata_0089D9A8");
extern unsigned char rdata_0089D9BC[] __asm__("rdata_0089D9BC");
extern unsigned char rdata_0089DA14[] __asm__("rdata_0089DA14");
extern unsigned char rdata_0089DA20[] __asm__("rdata_0089DA20");
extern unsigned char rdata_0089DA2C[] __asm__("rdata_0089DA2C");
extern unsigned char rdata_0089DA38[] __asm__("rdata_0089DA38");
extern unsigned char rdata_0089DA50[] __asm__("rdata_0089DA50");
extern unsigned char rdata_0089DA84[] __asm__("rdata_0089DA84");
extern unsigned char rdata_0089DA8C[] __asm__("rdata_0089DA8C");
extern unsigned char rdata_0089DAA8[] __asm__("rdata_0089DAA8");
extern unsigned char rdata_0089DAC4[] __asm__("rdata_0089DAC4");
extern unsigned char rdata_0089DAE0[] __asm__("rdata_0089DAE0");
extern unsigned char rdata_0089DAF8[] __asm__("rdata_0089DAF8");
extern unsigned char rdata_0089DB0C[] __asm__("rdata_0089DB0C");
extern unsigned char rdata_0089DB18[] __asm__("rdata_0089DB18");
extern unsigned char rdata_0089DB24[] __asm__("rdata_0089DB24");
extern unsigned char rdata_0089DB38[] __asm__("rdata_0089DB38");
extern unsigned char rdata_0089DB84[] __asm__("rdata_0089DB84");
extern unsigned char rdata_0089DBA0[] __asm__("rdata_0089DBA0");
extern unsigned char rdata_0089DBB0[] __asm__("rdata_0089DBB0");
extern unsigned char rdata_0089DBC8[] __asm__("rdata_0089DBC8");
extern unsigned char rdata_0089DBD8[] __asm__("rdata_0089DBD8");
extern unsigned char rdata_0089DBE8[] __asm__("rdata_0089DBE8");
extern unsigned char rdata_0089DC0C[] __asm__("rdata_0089DC0C");
extern unsigned char rdata_0089DC18[] __asm__("rdata_0089DC18");
extern unsigned char rdata_0089DC34[] __asm__("rdata_0089DC34");
extern unsigned char rdata_0089DC44[] __asm__("rdata_0089DC44");
extern unsigned char rdata_0089DC58[] __asm__("rdata_0089DC58");
extern unsigned char rdata_0089DC98[] __asm__("rdata_0089DC98");
extern unsigned char rdata_0089DCAC[] __asm__("rdata_0089DCAC");
extern unsigned char rdata_0089DCBC[] __asm__("rdata_0089DCBC");
extern unsigned char rdata_0089DCD4[] __asm__("rdata_0089DCD4");
extern unsigned char rdata_0089DCE8[] __asm__("rdata_0089DCE8");
extern unsigned char rdata_0089DD1C[] __asm__("rdata_0089DD1C");
extern unsigned char rdata_0089DD30[] __asm__("rdata_0089DD30");
extern unsigned char rdata_0089DD40[] __asm__("rdata_0089DD40");
extern unsigned char rdata_0089DD50[] __asm__("rdata_0089DD50");
extern unsigned char rdata_0089DD60[] __asm__("rdata_0089DD60");
extern unsigned char rdata_0089DD6C[] __asm__("rdata_0089DD6C");
extern unsigned char rdata_0089DDA4[] __asm__("rdata_0089DDA4");
extern unsigned char rdata_0089DDB4[] __asm__("rdata_0089DDB4");
extern unsigned char rdata_0089DDCC[] __asm__("rdata_0089DDCC");
extern unsigned char rdata_0089DDF4[] __asm__("rdata_0089DDF4");
extern unsigned char rdata_0089DE08[] __asm__("rdata_0089DE08");
extern unsigned char rdata_0089DE18[] __asm__("rdata_0089DE18");
extern unsigned char rdata_0089DEB8[] __asm__("rdata_0089DEB8");
extern unsigned char rdata_0089DEC8[] __asm__("rdata_0089DEC8");
extern unsigned char rdata_0089DED4[] __asm__("rdata_0089DED4");
extern unsigned char rdata_0089DEEC[] __asm__("rdata_0089DEEC");
extern unsigned char rdata_0089DF90[] __asm__("rdata_0089DF90");
extern unsigned char rdata_0089DFA0[] __asm__("rdata_0089DFA0");
extern unsigned char rdata_0089DFA4[] __asm__("rdata_0089DFA4");
extern unsigned char rdata_0089DFB0[] __asm__("rdata_0089DFB0");
extern unsigned char rdata_0089DFBC[] __asm__("rdata_0089DFBC");
extern unsigned char rdata_0089DFD0[] __asm__("rdata_0089DFD0");
extern unsigned char rdata_0089DFDC[] __asm__("rdata_0089DFDC");
extern unsigned char rdata_0089DFE4[] __asm__("rdata_0089DFE4");
extern unsigned char rdata_0089DFF8[] __asm__("rdata_0089DFF8");
extern unsigned char rdata_0089E008[] __asm__("rdata_0089E008");
extern unsigned char rdata_0089E024[] __asm__("rdata_0089E024");
extern unsigned char rdata_0089E084[] __asm__("rdata_0089E084");
extern unsigned char rdata_0089E08C[] __asm__("rdata_0089E08C");
extern unsigned char rdata_0089E098[] __asm__("rdata_0089E098");
extern unsigned char rdata_0089E0A4[] __asm__("rdata_0089E0A4");
extern unsigned char rdata_0089E0B0[] __asm__("rdata_0089E0B0");
extern unsigned char rdata_0089E0B8[] __asm__("rdata_0089E0B8");
extern unsigned char rdata_0089E0C4[] __asm__("rdata_0089E0C4");
extern unsigned char rdata_0089E134[] __asm__("rdata_0089E134");
extern unsigned char rdata_0089E158[] __asm__("rdata_0089E158");
extern unsigned char rdata_0089E16C[] __asm__("rdata_0089E16C");
extern unsigned char rdata_0089E194[] __asm__("rdata_0089E194");
extern unsigned char rdata_0089E1A4[] __asm__("rdata_0089E1A4");
extern unsigned char rdata_0089E1B0[] __asm__("rdata_0089E1B0");
extern unsigned char rdata_0089E1C4[] __asm__("rdata_0089E1C4");
extern unsigned char rdata_0089E1D4[] __asm__("rdata_0089E1D4");
extern unsigned char rdata_0089E1E8[] __asm__("rdata_0089E1E8");
extern unsigned char rdata_0089E1F4[] __asm__("rdata_0089E1F4");
extern unsigned char rdata_0089E1FC[] __asm__("rdata_0089E1FC");
extern unsigned char rdata_0089E20C[] __asm__("rdata_0089E20C");
extern unsigned char rdata_0089E21C[] __asm__("rdata_0089E21C");
extern unsigned char rdata_0089E234[] __asm__("rdata_0089E234");
extern unsigned char rdata_0089E244[] __asm__("rdata_0089E244");
extern unsigned char rdata_0089E258[] __asm__("rdata_0089E258");
extern unsigned char rdata_0089E27C[] __asm__("rdata_0089E27C");
extern unsigned char rdata_0089E284[] __asm__("rdata_0089E284");
extern unsigned char rdata_0089E29C[] __asm__("rdata_0089E29C");
extern unsigned char rdata_0089E2AC[] __asm__("rdata_0089E2AC");
extern unsigned char rdata_0089E2E8[] __asm__("rdata_0089E2E8");
extern unsigned char rdata_0089E2F8[] __asm__("rdata_0089E2F8");
extern unsigned char rdata_0089E308[] __asm__("rdata_0089E308");
extern unsigned char rdata_0089E318[] __asm__("rdata_0089E318");
extern unsigned char rdata_0089E328[] __asm__("rdata_0089E328");
extern unsigned char rdata_0089E338[] __asm__("rdata_0089E338");
extern unsigned char rdata_0089E348[] __asm__("rdata_0089E348");
extern unsigned char rdata_0089E358[] __asm__("rdata_0089E358");
extern unsigned char rdata_0089E360[] __asm__("rdata_0089E360");
extern unsigned char rdata_0089E36C[] __asm__("rdata_0089E36C");
extern unsigned char rdata_0089E378[] __asm__("rdata_0089E378");
extern unsigned char rdata_0089E384[] __asm__("rdata_0089E384");
extern unsigned char rdata_0089E398[] __asm__("rdata_0089E398");
extern unsigned char rdata_0089E3C4[] __asm__("rdata_0089E3C4");
extern unsigned char rdata_0089E3DC[] __asm__("rdata_0089E3DC");
extern unsigned char rdata_0089E3E8[] __asm__("rdata_0089E3E8");
extern unsigned char rdata_0089E3EC[] __asm__("rdata_0089E3EC");
extern unsigned char rdata_0089E418[] __asm__("rdata_0089E418");
extern unsigned char rdata_0089E43C[] __asm__("rdata_0089E43C");
extern unsigned char rdata_0089E444[] __asm__("rdata_0089E444");
extern unsigned char rdata_0089E44C[] __asm__("rdata_0089E44C");
extern unsigned char rdata_0089E458[] __asm__("rdata_0089E458");
extern unsigned char rdata_0089E464[] __asm__("rdata_0089E464");
extern unsigned char rdata_0089E46C[] __asm__("rdata_0089E46C");
extern unsigned char rdata_0089E474[] __asm__("rdata_0089E474");
extern unsigned char rdata_0089E490[] __asm__("rdata_0089E490");
extern unsigned char rdata_0089E4AC[] __asm__("rdata_0089E4AC");
extern unsigned char rdata_0089E52C[] __asm__("rdata_0089E52C");
extern unsigned char rdata_0089E540[] __asm__("rdata_0089E540");
extern unsigned char rdata_0089E55C[] __asm__("rdata_0089E55C");
extern unsigned char rdata_0089E568[] __asm__("rdata_0089E568");
extern unsigned char rdata_0089E580[] __asm__("rdata_0089E580");
extern unsigned char rdata_0089E58C[] __asm__("rdata_0089E58C");
extern unsigned char rdata_0089E5F0[] __asm__("rdata_0089E5F0");
extern unsigned char rdata_0089E600[] __asm__("rdata_0089E600");
extern unsigned char rdata_0089E610[] __asm__("rdata_0089E610");
extern unsigned char rdata_0089E624[] __asm__("rdata_0089E624");
extern unsigned char rdata_0089E650[] __asm__("rdata_0089E650");
extern unsigned char rdata_0089E6C0[] __asm__("rdata_0089E6C0");
extern unsigned char rdata_0089E6C8[] __asm__("rdata_0089E6C8");
extern unsigned char rdata_0089E6D4[] __asm__("rdata_0089E6D4");
extern unsigned char rdata_0089E6E4[] __asm__("rdata_0089E6E4");
extern unsigned char rdata_0089E710[] __asm__("rdata_0089E710");
extern unsigned char rdata_0089E71C[] __asm__("rdata_0089E71C");
extern unsigned char rdata_0089E724[] __asm__("rdata_0089E724");
extern unsigned char rdata_0089E730[] __asm__("rdata_0089E730");
extern unsigned char rdata_0089E740[] __asm__("rdata_0089E740");
extern unsigned char rdata_0089E790[] __asm__("rdata_0089E790");
extern unsigned char rdata_0089E7A0[] __asm__("rdata_0089E7A0");
extern unsigned char rdata_0089E7C8[] __asm__("rdata_0089E7C8");
extern unsigned char rdata_0089E7EC[] __asm__("rdata_0089E7EC");
extern unsigned char rdata_0089E868[] __asm__("rdata_0089E868");
extern unsigned char rdata_0089E898[] __asm__("rdata_0089E898");
extern unsigned char rdata_0089E8AC[] __asm__("rdata_0089E8AC");
extern unsigned char rdata_0089E8B8[] __asm__("rdata_0089E8B8");
extern unsigned char rdata_0089E8E4[] __asm__("rdata_0089E8E4");
extern unsigned char rdata_0089E914[] __asm__("rdata_0089E914");
extern unsigned char rdata_0089E930[] __asm__("rdata_0089E930");
extern unsigned char rdata_0089E940[] __asm__("rdata_0089E940");
extern unsigned char rdata_0089E954[] __asm__("rdata_0089E954");
extern unsigned char rdata_0089E960[] __asm__("rdata_0089E960");
extern unsigned char rdata_0089E96C[] __asm__("rdata_0089E96C");
extern unsigned char rdata_0089E978[] __asm__("rdata_0089E978");
extern unsigned char rdata_0089E980[] __asm__("rdata_0089E980");
extern unsigned char rdata_0089E9A0[] __asm__("rdata_0089E9A0");
extern unsigned char rdata_0089E9EC[] __asm__("rdata_0089E9EC");
extern unsigned char rdata_0089EA18[] __asm__("rdata_0089EA18");
extern unsigned char rdata_0089EA20[] __asm__("rdata_0089EA20");
extern unsigned char rdata_0089EA34[] __asm__("rdata_0089EA34");
extern unsigned char rdata_0089EA44[] __asm__("rdata_0089EA44");
extern unsigned char rdata_0089EA58[] __asm__("rdata_0089EA58");
extern unsigned char rdata_0089EA70[] __asm__("rdata_0089EA70");
extern unsigned char rdata_0089EA94[] __asm__("rdata_0089EA94");
extern unsigned char rdata_0089EAD4[] __asm__("rdata_0089EAD4");
extern unsigned char rdata_0089EAE8[] __asm__("rdata_0089EAE8");
extern unsigned char rdata_0089EB04[] __asm__("rdata_0089EB04");
extern unsigned char rdata_0089EB30[] __asm__("rdata_0089EB30");
extern unsigned char rdata_0089EB50[] __asm__("rdata_0089EB50");
extern unsigned char rdata_0089EB68[] __asm__("rdata_0089EB68");
extern unsigned char rdata_0089EB80[] __asm__("rdata_0089EB80");
extern unsigned char rdata_0089EB90[] __asm__("rdata_0089EB90");
extern unsigned char rdata_0089EB98[] __asm__("rdata_0089EB98");
extern unsigned char rdata_0089EBA0[] __asm__("rdata_0089EBA0");
extern unsigned char rdata_0089EBB8[] __asm__("rdata_0089EBB8");
extern unsigned char rdata_0089EBC0[] __asm__("rdata_0089EBC0");
extern unsigned char rdata_0089EBEC[] __asm__("rdata_0089EBEC");
extern unsigned char rdata_0089EC24[] __asm__("rdata_0089EC24");
extern unsigned char rdata_0089EC4C[] __asm__("rdata_0089EC4C");
extern unsigned char rdata_0089EC54[] __asm__("rdata_0089EC54");
extern unsigned char rdata_0089EC68[] __asm__("rdata_0089EC68");
extern unsigned char rdata_0089EC98[] __asm__("rdata_0089EC98");
extern unsigned char rdata_0089ECAC[] __asm__("rdata_0089ECAC");
extern unsigned char rdata_0089ECDC[] __asm__("rdata_0089ECDC");
extern unsigned char rdata_0089ECE8[] __asm__("rdata_0089ECE8");
extern unsigned char rdata_0089ED50[] __asm__("rdata_0089ED50");
extern unsigned char rdata_0089ED8C[] __asm__("rdata_0089ED8C");
extern unsigned char rdata_0089EDD0[] __asm__("rdata_0089EDD0");
extern unsigned char rdata_0089EDEC[] __asm__("rdata_0089EDEC");
extern unsigned char rdata_0089EE00[] __asm__("rdata_0089EE00");
extern unsigned char rdata_0089EE14[] __asm__("rdata_0089EE14");
extern unsigned char rdata_0089EE24[] __asm__("rdata_0089EE24");
extern unsigned char rdata_0089EE38[] __asm__("rdata_0089EE38");
extern unsigned char rdata_0089EE4C[] __asm__("rdata_0089EE4C");
extern unsigned char rdata_0089EE60[] __asm__("rdata_0089EE60");
extern unsigned char rdata_0089EE78[] __asm__("rdata_0089EE78");
extern unsigned char rdata_0089EE90[] __asm__("rdata_0089EE90");
extern unsigned char rdata_0089EED0[] __asm__("rdata_0089EED0");
extern unsigned char rdata_0089EF34[] __asm__("rdata_0089EF34");
extern unsigned char rdata_0089EF48[] __asm__("rdata_0089EF48");
extern unsigned char rdata_0089EF64[] __asm__("rdata_0089EF64");
extern unsigned char rdata_0089EF80[] __asm__("rdata_0089EF80");
extern unsigned char rdata_0089EF98[] __asm__("rdata_0089EF98");
extern unsigned char rdata_0089EFAC[] __asm__("rdata_0089EFAC");
extern unsigned char rdata_0089EFC0[] __asm__("rdata_0089EFC0");
extern unsigned char rdata_0089EFD4[] __asm__("rdata_0089EFD4");
extern unsigned char rdata_0089EFD8[] __asm__("rdata_0089EFD8");
extern unsigned char rdata_0089F008[] __asm__("rdata_0089F008");
extern unsigned char rdata_0089F044[] __asm__("rdata_0089F044");
extern unsigned char rdata_0089F054[] __asm__("rdata_0089F054");
extern unsigned char rdata_0089F064[] __asm__("rdata_0089F064");
extern unsigned char rdata_0089F098[] __asm__("rdata_0089F098");
extern unsigned char rdata_0089F0B4[] __asm__("rdata_0089F0B4");
extern unsigned char rdata_0089F0D0[] __asm__("rdata_0089F0D0");
extern unsigned char rdata_0089F0EC[] __asm__("rdata_0089F0EC");
extern unsigned char rdata_0089F108[] __asm__("rdata_0089F108");
extern unsigned char rdata_0089F124[] __asm__("rdata_0089F124");
extern unsigned char rdata_0089F170[] __asm__("rdata_0089F170");
extern unsigned char rdata_0089F198[] __asm__("rdata_0089F198");
extern unsigned char rdata_0089F1B4[] __asm__("rdata_0089F1B4");
extern unsigned char rdata_0089F248[] __asm__("rdata_0089F248");
extern unsigned char rdata_0089F24C[] __asm__("rdata_0089F24C");
extern unsigned char rdata_0089F254[] __asm__("rdata_0089F254");
extern unsigned char rdata_0089F258[] __asm__("rdata_0089F258");
extern unsigned char rdata_0089F25C[] __asm__("rdata_0089F25C");
extern unsigned char rdata_0089F260[] __asm__("rdata_0089F260");
extern unsigned char rdata_0089F264[] __asm__("rdata_0089F264");
extern unsigned char rdata_0089F274[] __asm__("rdata_0089F274");
extern unsigned char rdata_0089F298[] __asm__("rdata_0089F298");
extern unsigned char rdata_0089F3C0[] __asm__("rdata_0089F3C0");
extern unsigned char rdata_0089F3C4[] __asm__("rdata_0089F3C4");
extern unsigned char rdata_0089F71C[] __asm__("rdata_0089F71C");
extern unsigned char rdata_0089F730[] __asm__("rdata_0089F730");
extern unsigned char rdata_0089F744[] __asm__("rdata_0089F744");
extern unsigned char rdata_0089F75C[] __asm__("rdata_0089F75C");
extern unsigned char rdata_0089F774[] __asm__("rdata_0089F774");
extern unsigned char rdata_0089F794[] __asm__("rdata_0089F794");
extern unsigned char rdata_0089F7B4[] __asm__("rdata_0089F7B4");
extern unsigned char rdata_0089F7C4[] __asm__("rdata_0089F7C4");
extern unsigned char rdata_0089F7DC[] __asm__("rdata_0089F7DC");
extern unsigned char rdata_0089F7EC[] __asm__("rdata_0089F7EC");
extern unsigned char rdata_0089F814[] __asm__("rdata_0089F814");
extern unsigned char rdata_0089F828[] __asm__("rdata_0089F828");
extern unsigned char rdata_0089F83C[] __asm__("rdata_0089F83C");
extern unsigned char rdata_0089F84C[] __asm__("rdata_0089F84C");
extern unsigned char rdata_0089F85C[] __asm__("rdata_0089F85C");
extern unsigned char rdata_0089F86C[] __asm__("rdata_0089F86C");
extern unsigned char rdata_0089F87C[] __asm__("rdata_0089F87C");
extern unsigned char rdata_0089F89C[] __asm__("rdata_0089F89C");
extern unsigned char rdata_0089F8AC[] __asm__("rdata_0089F8AC");
extern unsigned char rdata_0089F8D0[] __asm__("rdata_0089F8D0");
extern unsigned char rdata_0089F8EC[] __asm__("rdata_0089F8EC");
extern unsigned char rdata_0089F904[] __asm__("rdata_0089F904");
extern unsigned char rdata_0089F914[] __asm__("rdata_0089F914");
extern unsigned char rdata_0089F928[] __asm__("rdata_0089F928");
extern unsigned char rdata_0089F934[] __asm__("rdata_0089F934");
extern unsigned char rdata_0089F948[] __asm__("rdata_0089F948");
extern unsigned char rdata_0089F954[] __asm__("rdata_0089F954");
extern unsigned char rdata_0089F960[] __asm__("rdata_0089F960");
extern unsigned char rdata_0089F974[] __asm__("rdata_0089F974");
extern unsigned char rdata_0089F980[] __asm__("rdata_0089F980");
extern unsigned char rdata_0089F99C[] __asm__("rdata_0089F99C");
extern unsigned char rdata_0089F9B0[] __asm__("rdata_0089F9B0");
extern unsigned char rdata_0089F9C8[] __asm__("rdata_0089F9C8");
extern unsigned char rdata_0089F9D8[] __asm__("rdata_0089F9D8");
extern unsigned char rdata_0089F9F4[] __asm__("rdata_0089F9F4");
extern unsigned char rdata_0089FA08[] __asm__("rdata_0089FA08");
extern unsigned char rdata_0089FA24[] __asm__("rdata_0089FA24");
extern unsigned char rdata_0089FA38[] __asm__("rdata_0089FA38");
extern unsigned char rdata_0089FA4C[] __asm__("rdata_0089FA4C");
extern unsigned char rdata_0089FA70[] __asm__("rdata_0089FA70");
extern unsigned char rdata_0089FA88[] __asm__("rdata_0089FA88");
extern unsigned char rdata_0089FAA8[] __asm__("rdata_0089FAA8");
extern unsigned char rdata_0089FAC0[] __asm__("rdata_0089FAC0");
extern unsigned char rdata_0089FAD4[] __asm__("rdata_0089FAD4");
extern unsigned char rdata_0089FAF0[] __asm__("rdata_0089FAF0");
extern unsigned char rdata_0089FAFC[] __asm__("rdata_0089FAFC");
extern unsigned char rdata_0089FB14[] __asm__("rdata_0089FB14");
extern unsigned char rdata_0089FB28[] __asm__("rdata_0089FB28");
extern unsigned char rdata_0089FB44[] __asm__("rdata_0089FB44");
extern unsigned char rdata_0089FB5C[] __asm__("rdata_0089FB5C");
extern unsigned char rdata_0089FB74[] __asm__("rdata_0089FB74");
extern unsigned char rdata_0089FB90[] __asm__("rdata_0089FB90");
extern unsigned char rdata_0089FBAC[] __asm__("rdata_0089FBAC");
extern unsigned char rdata_0089FBDC[] __asm__("rdata_0089FBDC");
extern unsigned char rdata_0089FBEC[] __asm__("rdata_0089FBEC");
extern unsigned char rdata_0089FC14[] __asm__("rdata_0089FC14");
extern unsigned char rdata_0089FC24[] __asm__("rdata_0089FC24");
extern unsigned char rdata_0089FC38[] __asm__("rdata_0089FC38");
extern unsigned char rdata_0089FC4C[] __asm__("rdata_0089FC4C");
extern unsigned char rdata_0089FC64[] __asm__("rdata_0089FC64");
extern unsigned char rdata_0089FC6C[] __asm__("rdata_0089FC6C");
extern unsigned char rdata_0089FC78[] __asm__("rdata_0089FC78");
extern unsigned char rdata_0089FC80[] __asm__("rdata_0089FC80");
extern unsigned char rdata_0089FC88[] __asm__("rdata_0089FC88");
extern unsigned char rdata_0089FC90[] __asm__("rdata_0089FC90");
extern unsigned char rdata_0089FC98[] __asm__("rdata_0089FC98");
extern unsigned char rdata_0089FCA0[] __asm__("rdata_0089FCA0");
extern unsigned char rdata_0089FCA8[] __asm__("rdata_0089FCA8");
extern unsigned char rdata_0089FCB0[] __asm__("rdata_0089FCB0");
extern unsigned char rdata_0089FCBC[] __asm__("rdata_0089FCBC");
extern unsigned char rdata_0089FCC4[] __asm__("rdata_0089FCC4");
extern unsigned char rdata_0089FCCC[] __asm__("rdata_0089FCCC");
extern unsigned char rdata_0089FCD4[] __asm__("rdata_0089FCD4");
extern unsigned char rdata_0089FCE0[] __asm__("rdata_0089FCE0");
extern unsigned char rdata_0089FCE8[] __asm__("rdata_0089FCE8");
extern unsigned char rdata_0089FCF0[] __asm__("rdata_0089FCF0");
extern unsigned char rdata_0089FCF8[] __asm__("rdata_0089FCF8");
extern unsigned char rdata_0089FD00[] __asm__("rdata_0089FD00");
extern unsigned char rdata_0089FD08[] __asm__("rdata_0089FD08");
extern unsigned char rdata_0089FD10[] __asm__("rdata_0089FD10");
extern unsigned char rdata_0089FD18[] __asm__("rdata_0089FD18");
extern unsigned char rdata_0089FD20[] __asm__("rdata_0089FD20");
extern unsigned char rdata_0089FD2C[] __asm__("rdata_0089FD2C");
extern unsigned char rdata_0089FD34[] __asm__("rdata_0089FD34");
extern unsigned char rdata_0089FD3C[] __asm__("rdata_0089FD3C");
extern unsigned char rdata_0089FD44[] __asm__("rdata_0089FD44");
extern unsigned char rdata_0089FD4C[] __asm__("rdata_0089FD4C");
extern unsigned char rdata_0089FD54[] __asm__("rdata_0089FD54");
extern unsigned char rdata_0089FD5C[] __asm__("rdata_0089FD5C");
extern unsigned char rdata_0089FD64[] __asm__("rdata_0089FD64");
extern unsigned char rdata_0089FD6C[] __asm__("rdata_0089FD6C");
extern unsigned char rdata_0089FD74[] __asm__("rdata_0089FD74");
extern unsigned char rdata_0089FD7C[] __asm__("rdata_0089FD7C");
extern unsigned char rdata_0089FD84[] __asm__("rdata_0089FD84");
extern unsigned char rdata_0089FD8C[] __asm__("rdata_0089FD8C");
extern unsigned char rdata_0089FD94[] __asm__("rdata_0089FD94");
extern unsigned char rdata_0089FD9C[] __asm__("rdata_0089FD9C");
extern unsigned char rdata_0089FDA4[] __asm__("rdata_0089FDA4");
extern unsigned char rdata_0089FDAC[] __asm__("rdata_0089FDAC");
extern unsigned char rdata_0089FDB4[] __asm__("rdata_0089FDB4");
extern unsigned char rdata_0089FDC0[] __asm__("rdata_0089FDC0");
extern unsigned char rdata_0089FDC8[] __asm__("rdata_0089FDC8");
extern unsigned char rdata_0089FDD0[] __asm__("rdata_0089FDD0");
extern unsigned char rdata_0089FDEC[] __asm__("rdata_0089FDEC");
extern unsigned char rdata_0089FE04[] __asm__("rdata_0089FE04");
extern unsigned char rdata_0089FE0C[] __asm__("rdata_0089FE0C");
extern unsigned char rdata_0089FE24[] __asm__("rdata_0089FE24");
extern unsigned char rdata_0089FE2C[] __asm__("rdata_0089FE2C");
extern unsigned char rdata_0089FE44[] __asm__("rdata_0089FE44");
extern unsigned char rdata_0089FE4C[] __asm__("rdata_0089FE4C");
extern unsigned char rdata_0089FE64[] __asm__("rdata_0089FE64");
extern unsigned char rdata_0089FE6C[] __asm__("rdata_0089FE6C");
extern unsigned char rdata_0089FE80[] __asm__("rdata_0089FE80");
extern unsigned char rdata_0089FE88[] __asm__("rdata_0089FE88");
extern unsigned char rdata_0089FEA0[] __asm__("rdata_0089FEA0");
extern unsigned char rdata_0089FEA8[] __asm__("rdata_0089FEA8");
extern unsigned char rdata_0089FEC0[] __asm__("rdata_0089FEC0");
extern unsigned char rdata_0089FEC8[] __asm__("rdata_0089FEC8");
extern unsigned char rdata_0089FEE0[] __asm__("rdata_0089FEE0");
extern unsigned char rdata_0089FEF8[] __asm__("rdata_0089FEF8");
extern unsigned char rdata_0089FF00[] __asm__("rdata_0089FF00");
extern unsigned char rdata_0089FF18[] __asm__("rdata_0089FF18");
extern unsigned char rdata_0089FF20[] __asm__("rdata_0089FF20");
extern unsigned char rdata_0089FF40[] __asm__("rdata_0089FF40");
extern unsigned char rdata_0089FF50[] __asm__("rdata_0089FF50");
extern unsigned char rdata_0089FF60[] __asm__("rdata_0089FF60");
extern unsigned char rdata_0089FF78[] __asm__("rdata_0089FF78");
extern unsigned char rdata_0089FF84[] __asm__("rdata_0089FF84");
extern unsigned char rdata_0089FF94[] __asm__("rdata_0089FF94");
extern unsigned char rdata_0089FFA8[] __asm__("rdata_0089FFA8");
extern unsigned char rdata_0089FFC0[] __asm__("rdata_0089FFC0");
extern unsigned char rdata_0089FFCC[] __asm__("rdata_0089FFCC");
extern unsigned char rdata_0089FFE0[] __asm__("rdata_0089FFE0");
extern unsigned char rdata_0089FFF8[] __asm__("rdata_0089FFF8");
extern unsigned char rdata_008A000C[] __asm__("rdata_008A000C");
extern unsigned char rdata_008A0024[] __asm__("rdata_008A0024");
extern unsigned char rdata_008A0034[] __asm__("rdata_008A0034");
extern unsigned char rdata_008A0040[] __asm__("rdata_008A0040");
extern unsigned char rdata_008A004C[] __asm__("rdata_008A004C");
extern unsigned char rdata_008A005C[] __asm__("rdata_008A005C");
extern unsigned char rdata_008A0070[] __asm__("rdata_008A0070");
extern unsigned char rdata_008A007C[] __asm__("rdata_008A007C");
extern unsigned char rdata_008A0084[] __asm__("rdata_008A0084");
extern unsigned char rdata_008A0090[] __asm__("rdata_008A0090");
extern unsigned char rdata_008A00A8[] __asm__("rdata_008A00A8");
extern unsigned char rdata_008A00B8[] __asm__("rdata_008A00B8");
extern unsigned char rdata_008A00CC[] __asm__("rdata_008A00CC");
extern unsigned char rdata_008A00DC[] __asm__("rdata_008A00DC");
extern unsigned char rdata_008A00EC[] __asm__("rdata_008A00EC");
extern unsigned char rdata_008A00F8[] __asm__("rdata_008A00F8");
extern unsigned char rdata_008A0104[] __asm__("rdata_008A0104");
extern unsigned char rdata_008A0114[] __asm__("rdata_008A0114");
extern unsigned char rdata_008A0128[] __asm__("rdata_008A0128");
extern unsigned char rdata_008A0138[] __asm__("rdata_008A0138");
extern unsigned char rdata_008A0148[] __asm__("rdata_008A0148");
extern unsigned char rdata_008A0158[] __asm__("rdata_008A0158");
extern unsigned char rdata_008A0174[] __asm__("rdata_008A0174");
extern unsigned char rdata_008A0188[] __asm__("rdata_008A0188");
extern unsigned char rdata_008A01A0[] __asm__("rdata_008A01A0");
extern unsigned char rdata_008A01B4[] __asm__("rdata_008A01B4");
extern unsigned char rdata_008A01C8[] __asm__("rdata_008A01C8");
extern unsigned char rdata_008A01D8[] __asm__("rdata_008A01D8");
extern unsigned char rdata_008A01E0[] __asm__("rdata_008A01E0");
extern unsigned char rdata_008A01EC[] __asm__("rdata_008A01EC");
extern unsigned char rdata_008A0204[] __asm__("rdata_008A0204");
extern unsigned char rdata_008A0220[] __asm__("rdata_008A0220");
extern unsigned char rdata_008A0234[] __asm__("rdata_008A0234");
extern unsigned char rdata_008A0248[] __asm__("rdata_008A0248");
extern unsigned char rdata_008A025C[] __asm__("rdata_008A025C");
extern unsigned char rdata_008A026C[] __asm__("rdata_008A026C");
extern unsigned char rdata_008A0280[] __asm__("rdata_008A0280");
extern unsigned char rdata_008A029C[] __asm__("rdata_008A029C");
extern unsigned char rdata_008A02A0[] __asm__("rdata_008A02A0");
extern unsigned char rdata_008A0490[] __asm__("rdata_008A0490");
extern unsigned char rdata_008A04A4[] __asm__("rdata_008A04A4");
extern unsigned char rdata_008A04B8[] __asm__("rdata_008A04B8");
extern unsigned char rdata_008A04C4[] __asm__("rdata_008A04C4");
extern unsigned char rdata_008A04DC[] __asm__("rdata_008A04DC");
extern unsigned char rdata_008A04EC[] __asm__("rdata_008A04EC");
extern unsigned char rdata_008A0500[] __asm__("rdata_008A0500");
extern unsigned char rdata_008A050C[] __asm__("rdata_008A050C");
extern unsigned char rdata_008A0510[] __asm__("rdata_008A0510");
extern unsigned char rdata_008A0524[] __asm__("rdata_008A0524");
extern unsigned char rdata_008A0548[] __asm__("rdata_008A0548");
extern unsigned char rdata_008A0554[] __asm__("rdata_008A0554");
extern unsigned char rdata_008A0568[] __asm__("rdata_008A0568");
extern unsigned char rdata_008A0580[] __asm__("rdata_008A0580");
extern unsigned char rdata_008A0598[] __asm__("rdata_008A0598");
extern unsigned char rdata_008A05A8[] __asm__("rdata_008A05A8");
extern unsigned char rdata_008A05B8[] __asm__("rdata_008A05B8");
extern unsigned char rdata_008A05D0[] __asm__("rdata_008A05D0");
extern unsigned char rdata_008A05D8[] __asm__("rdata_008A05D8");
extern unsigned char rdata_008A05E0[] __asm__("rdata_008A05E0");
extern unsigned char rdata_008A05E8[] __asm__("rdata_008A05E8");
extern unsigned char rdata_008A05F4[] __asm__("rdata_008A05F4");
extern unsigned char rdata_008A0600[] __asm__("rdata_008A0600");
extern unsigned char rdata_008A060C[] __asm__("rdata_008A060C");
extern unsigned char rdata_008A0610[] __asm__("rdata_008A0610");
extern unsigned char rdata_008A061C[] __asm__("rdata_008A061C");
extern unsigned char rdata_008A0624[] __asm__("rdata_008A0624");
extern unsigned char rdata_008A062C[] __asm__("rdata_008A062C");
extern unsigned char rdata_008A0634[] __asm__("rdata_008A0634");
extern unsigned char rdata_008A063C[] __asm__("rdata_008A063C");
extern unsigned char rdata_008A0644[] __asm__("rdata_008A0644");
extern unsigned char rdata_008A064C[] __asm__("rdata_008A064C");
extern unsigned char rdata_008A0654[] __asm__("rdata_008A0654");
extern unsigned char rdata_008A065C[] __asm__("rdata_008A065C");
extern unsigned char rdata_008A0678[] __asm__("rdata_008A0678");
extern unsigned char rdata_008A06DC[] __asm__("rdata_008A06DC");
extern unsigned char rdata_008A071C[] __asm__("rdata_008A071C");
extern unsigned char rdata_008A0758[] __asm__("rdata_008A0758");
extern unsigned char rdata_008A0770[] __asm__("rdata_008A0770");
extern unsigned char rdata_008A0788[] __asm__("rdata_008A0788");
extern unsigned char rdata_008A0B8C[] __asm__("rdata_008A0B8C");
extern unsigned char rdata_008A0BAC[] __asm__("rdata_008A0BAC");
extern unsigned char rdata_008A0BB8[] __asm__("rdata_008A0BB8");
extern unsigned char rdata_008A0BBC[] __asm__("rdata_008A0BBC");
extern unsigned char rdata_008A0BCC[] __asm__("rdata_008A0BCC");
extern unsigned char rdata_008A0BD8[] __asm__("rdata_008A0BD8");
extern unsigned char rdata_008A0BE8[] __asm__("rdata_008A0BE8");
extern unsigned char rdata_008A0BF8[] __asm__("rdata_008A0BF8");
extern unsigned char rdata_008A0C04[] __asm__("rdata_008A0C04");
extern unsigned char rdata_008A0C10[] __asm__("rdata_008A0C10");
extern unsigned char rdata_008A0C18[] __asm__("rdata_008A0C18");
extern unsigned char rdata_008A0C24[] __asm__("rdata_008A0C24");
extern unsigned char rdata_008A0C2C[] __asm__("rdata_008A0C2C");
extern unsigned char rdata_008A0C38[] __asm__("rdata_008A0C38");
extern unsigned char rdata_008A0C40[] __asm__("rdata_008A0C40");
extern unsigned char rdata_008A0C48[] __asm__("rdata_008A0C48");
extern unsigned char rdata_008A0C50[] __asm__("rdata_008A0C50");
extern unsigned char rdata_008A0C58[] __asm__("rdata_008A0C58");
extern unsigned char rdata_008A0C60[] __asm__("rdata_008A0C60");
extern unsigned char rdata_008A0C68[] __asm__("rdata_008A0C68");
extern unsigned char rdata_008A0C84[] __asm__("rdata_008A0C84");
extern unsigned char rdata_008A0C90[] __asm__("rdata_008A0C90");
extern unsigned char rdata_008A0CA4[] __asm__("rdata_008A0CA4");
extern unsigned char rdata_008A0CB0[] __asm__("rdata_008A0CB0");
extern unsigned char rdata_008A0CC0[] __asm__("rdata_008A0CC0");
extern unsigned char rdata_008A0CC8[] __asm__("rdata_008A0CC8");
extern unsigned char rdata_008A0CD0[] __asm__("rdata_008A0CD0");
extern unsigned char rdata_008A0CDC[] __asm__("rdata_008A0CDC");
extern unsigned char rdata_008A0CE4[] __asm__("rdata_008A0CE4");
extern unsigned char rdata_008A0CF0[] __asm__("rdata_008A0CF0");
extern unsigned char rdata_008A0CF8[] __asm__("rdata_008A0CF8");
extern unsigned char rdata_008A0D00[] __asm__("rdata_008A0D00");
extern unsigned char rdata_008A0D48[] __asm__("rdata_008A0D48");
extern unsigned char rdata_008A0D54[] __asm__("rdata_008A0D54");
extern unsigned char rdata_008A0D5C[] __asm__("rdata_008A0D5C");
extern unsigned char rdata_008A0D74[] __asm__("rdata_008A0D74");
extern unsigned char rdata_008A0D80[] __asm__("rdata_008A0D80");
extern unsigned char rdata_008A0D88[] __asm__("rdata_008A0D88");
extern unsigned char rdata_008A0D90[] __asm__("rdata_008A0D90");
extern unsigned char rdata_008A0D98[] __asm__("rdata_008A0D98");
extern unsigned char rdata_008A0DB4[] __asm__("rdata_008A0DB4");
extern unsigned char rdata_008A0DD4[] __asm__("rdata_008A0DD4");
extern unsigned char rdata_008A0DE0[] __asm__("rdata_008A0DE0");
extern unsigned char rdata_008A0DEC[] __asm__("rdata_008A0DEC");
extern unsigned char rdata_008A0E00[] __asm__("rdata_008A0E00");
extern unsigned char rdata_008A0ECC[] __asm__("rdata_008A0ECC");
extern unsigned char rdata_008A0EFC[] __asm__("rdata_008A0EFC");
extern unsigned char rdata_008A0F18[] __asm__("rdata_008A0F18");
extern unsigned char rdata_008A0F24[] __asm__("rdata_008A0F24");
extern unsigned char rdata_008A0F30[] __asm__("rdata_008A0F30");
extern unsigned char rdata_008A0F4C[] __asm__("rdata_008A0F4C");
extern unsigned char rdata_008A0F64[] __asm__("rdata_008A0F64");
extern unsigned char rdata_008A0F7C[] __asm__("rdata_008A0F7C");
extern unsigned char rdata_008A0F88[] __asm__("rdata_008A0F88");
extern unsigned char rdata_008A0F90[] __asm__("rdata_008A0F90");
extern unsigned char rdata_008A0F98[] __asm__("rdata_008A0F98");
extern unsigned char rdata_008A0FB0[] __asm__("rdata_008A0FB0");
extern unsigned char rdata_008A0FBC[] __asm__("rdata_008A0FBC");
extern unsigned char rdata_008A0FEC[] __asm__("rdata_008A0FEC");
extern unsigned char rdata_008A0FF8[] __asm__("rdata_008A0FF8");
extern unsigned char rdata_008A1008[] __asm__("rdata_008A1008");
extern unsigned char rdata_008A1014[] __asm__("rdata_008A1014");
extern unsigned char rdata_008A1020[] __asm__("rdata_008A1020");
extern unsigned char rdata_008A102C[] __asm__("rdata_008A102C");
extern unsigned char rdata_008A1034[] __asm__("rdata_008A1034");
extern unsigned char rdata_008A1058[] __asm__("rdata_008A1058");
extern unsigned char rdata_008A1068[] __asm__("rdata_008A1068");
extern unsigned char rdata_008A108C[] __asm__("rdata_008A108C");
extern unsigned char rdata_008A10A8[] __asm__("rdata_008A10A8");
extern unsigned char rdata_008A10CC[] __asm__("rdata_008A10CC");
extern unsigned char rdata_008A10F4[] __asm__("rdata_008A10F4");
extern unsigned char rdata_008A111C[] __asm__("rdata_008A111C");
extern unsigned char rdata_008A1148[] __asm__("rdata_008A1148");
extern unsigned char rdata_008A1154[] __asm__("rdata_008A1154");
extern unsigned char rdata_008A1160[] __asm__("rdata_008A1160");
extern unsigned char rdata_008A1168[] __asm__("rdata_008A1168");
extern unsigned char rdata_008A1174[] __asm__("rdata_008A1174");
extern unsigned char rdata_008A1180[] __asm__("rdata_008A1180");
extern unsigned char rdata_008A118C[] __asm__("rdata_008A118C");
extern unsigned char rdata_008A1198[] __asm__("rdata_008A1198");
extern unsigned char rdata_008A11A0[] __asm__("rdata_008A11A0");
extern unsigned char rdata_008A11A8[] __asm__("rdata_008A11A8");
extern unsigned char rdata_008A11B0[] __asm__("rdata_008A11B0");
extern unsigned char rdata_008A11BC[] __asm__("rdata_008A11BC");
extern unsigned char rdata_008A11C4[] __asm__("rdata_008A11C4");
extern unsigned char rdata_008A11CC[] __asm__("rdata_008A11CC");
extern unsigned char rdata_008A11D8[] __asm__("rdata_008A11D8");
extern unsigned char rdata_008A11E0[] __asm__("rdata_008A11E0");
extern unsigned char rdata_008A11EC[] __asm__("rdata_008A11EC");
extern unsigned char rdata_008A11F4[] __asm__("rdata_008A11F4");
extern unsigned char rdata_008A11FC[] __asm__("rdata_008A11FC");
extern unsigned char rdata_008A120C[] __asm__("rdata_008A120C");
extern unsigned char rdata_008A1214[] __asm__("rdata_008A1214");
extern unsigned char rdata_008A121C[] __asm__("rdata_008A121C");
extern unsigned char rdata_008A1224[] __asm__("rdata_008A1224");
extern unsigned char rdata_008A122C[] __asm__("rdata_008A122C");
extern unsigned char rdata_008A1238[] __asm__("rdata_008A1238");
extern unsigned char rdata_008A1244[] __asm__("rdata_008A1244");
extern unsigned char rdata_008A1258[] __asm__("rdata_008A1258");
extern unsigned char rdata_008A126C[] __asm__("rdata_008A126C");
extern unsigned char rdata_008A1274[] __asm__("rdata_008A1274");
extern unsigned char rdata_008A1280[] __asm__("rdata_008A1280");
extern unsigned char rdata_008A128C[] __asm__("rdata_008A128C");
extern unsigned char rdata_008A1294[] __asm__("rdata_008A1294");
extern unsigned char rdata_008A12B0[] __asm__("rdata_008A12B0");
extern unsigned char rdata_008A12BC[] __asm__("rdata_008A12BC");
extern unsigned char rdata_008A12D0[] __asm__("rdata_008A12D0");
extern unsigned char rdata_008A12E8[] __asm__("rdata_008A12E8");
extern unsigned char rdata_008A12F8[] __asm__("rdata_008A12F8");
extern unsigned char rdata_008A1304[] __asm__("rdata_008A1304");
extern unsigned char rdata_008A1314[] __asm__("rdata_008A1314");
extern unsigned char rdata_008A1320[] __asm__("rdata_008A1320");
extern unsigned char rdata_008A1348[] __asm__("rdata_008A1348");
extern unsigned char rdata_008A1358[] __asm__("rdata_008A1358");
extern unsigned char rdata_008A136C[] __asm__("rdata_008A136C");
extern unsigned char rdata_008A1374[] __asm__("rdata_008A1374");
extern unsigned char rdata_008A1388[] __asm__("rdata_008A1388");
extern unsigned char rdata_008A139C[] __asm__("rdata_008A139C");
extern unsigned char rdata_008A1448[] __asm__("rdata_008A1448");
extern unsigned char rdata_008A1490[] __asm__("rdata_008A1490");
extern unsigned char rdata_008A159C[] __asm__("rdata_008A159C");
extern unsigned char rdata_008A15A8[] __asm__("rdata_008A15A8");
extern unsigned char rdata_008A15B4[] __asm__("rdata_008A15B4");
extern unsigned char rdata_008A15C0[] __asm__("rdata_008A15C0");
extern unsigned char rdata_008A15C8[] __asm__("rdata_008A15C8");
extern unsigned char rdata_008A15D0[] __asm__("rdata_008A15D0");
extern unsigned char rdata_008A15D4[] __asm__("rdata_008A15D4");
extern unsigned char rdata_008A15F4[] __asm__("rdata_008A15F4");
extern unsigned char rdata_008A160C[] __asm__("rdata_008A160C");
extern unsigned char rdata_008A161C[] __asm__("rdata_008A161C");
extern unsigned char rdata_008A1630[] __asm__("rdata_008A1630");
extern unsigned char rdata_008A163C[] __asm__("rdata_008A163C");
extern unsigned char rdata_008A164C[] __asm__("rdata_008A164C");
extern unsigned char rdata_008A1658[] __asm__("rdata_008A1658");
extern unsigned char rdata_008A1664[] __asm__("rdata_008A1664");
extern unsigned char rdata_008A1680[] __asm__("rdata_008A1680");
extern unsigned char rdata_008A1690[] __asm__("rdata_008A1690");
extern unsigned char rdata_008A16A4[] __asm__("rdata_008A16A4");
extern unsigned char rdata_008A16B0[] __asm__("rdata_008A16B0");
extern unsigned char rdata_008A16C4[] __asm__("rdata_008A16C4");
extern unsigned char rdata_008A16D0[] __asm__("rdata_008A16D0");
extern unsigned char rdata_008A173C[] __asm__("rdata_008A173C");
extern unsigned char rdata_008A1744[] __asm__("rdata_008A1744");
extern unsigned char rdata_008A1750[] __asm__("rdata_008A1750");
extern unsigned char rdata_008A1764[] __asm__("rdata_008A1764");
extern unsigned char rdata_008A179C[] __asm__("rdata_008A179C");
extern unsigned char rdata_008A17D0[] __asm__("rdata_008A17D0");
extern unsigned char rdata_008A17E0[] __asm__("rdata_008A17E0");
extern unsigned char rdata_008A1810[] __asm__("rdata_008A1810");
extern unsigned char rdata_008A182C[] __asm__("rdata_008A182C");
extern unsigned char rdata_008A183C[] __asm__("rdata_008A183C");
extern unsigned char rdata_008A1850[] __asm__("rdata_008A1850");
extern unsigned char rdata_008A1864[] __asm__("rdata_008A1864");
extern unsigned char rdata_008A1878[] __asm__("rdata_008A1878");
extern unsigned char rdata_008A18F0[] __asm__("rdata_008A18F0");
extern unsigned char rdata_008A18F8[] __asm__("rdata_008A18F8");
extern unsigned char rdata_008A1908[] __asm__("rdata_008A1908");
extern unsigned char rdata_008A1914[] __asm__("rdata_008A1914");
extern unsigned char rdata_008A1924[] __asm__("rdata_008A1924");
extern unsigned char rdata_008A1934[] __asm__("rdata_008A1934");
extern unsigned char rdata_008A1944[] __asm__("rdata_008A1944");
extern unsigned char rdata_008A1964[] __asm__("rdata_008A1964");
extern unsigned char rdata_008A1970[] __asm__("rdata_008A1970");
extern unsigned char rdata_008A1B68[] __asm__("rdata_008A1B68");
extern unsigned char rdata_008A1B70[] __asm__("rdata_008A1B70");
extern unsigned char rdata_008A1BAC[] __asm__("rdata_008A1BAC");
extern unsigned char rdata_008A1BC0[] __asm__("rdata_008A1BC0");
extern unsigned char rdata_008A1BD0[] __asm__("rdata_008A1BD0");
extern unsigned char rdata_008A1BE0[] __asm__("rdata_008A1BE0");
extern unsigned char rdata_008A1BEC[] __asm__("rdata_008A1BEC");
extern unsigned char rdata_008A1BF4[] __asm__("rdata_008A1BF4");
extern unsigned char rdata_008A1C00[] __asm__("rdata_008A1C00");
extern unsigned char rdata_008A1C0C[] __asm__("rdata_008A1C0C");
extern unsigned char rdata_008A1C20[] __asm__("rdata_008A1C20");
extern unsigned char rdata_008A1C34[] __asm__("rdata_008A1C34");
extern unsigned char rdata_008A1C48[] __asm__("rdata_008A1C48");
extern unsigned char rdata_008A1C84[] __asm__("rdata_008A1C84");
extern unsigned char rdata_008A1C94[] __asm__("rdata_008A1C94");
extern unsigned char rdata_008A1CDC[] __asm__("rdata_008A1CDC");
extern unsigned char rdata_008A1D2C[] __asm__("rdata_008A1D2C");
extern unsigned char rdata_008A1D40[] __asm__("rdata_008A1D40");
extern unsigned char rdata_008A1D58[] __asm__("rdata_008A1D58");
extern unsigned char rdata_008A1DA8[] __asm__("rdata_008A1DA8");
extern unsigned char rdata_008A1DC8[] __asm__("rdata_008A1DC8");
extern unsigned char rdata_008A1E10[] __asm__("rdata_008A1E10");
extern unsigned char rdata_008A1E54[] __asm__("rdata_008A1E54");
extern unsigned char rdata_008A1E64[] __asm__("rdata_008A1E64");
extern unsigned char rdata_008A1E6C[] __asm__("rdata_008A1E6C");
extern unsigned char rdata_008A1EB8[] __asm__("rdata_008A1EB8");
extern unsigned char rdata_008A1EC8[] __asm__("rdata_008A1EC8");
extern unsigned char rdata_008A1EE0[] __asm__("rdata_008A1EE0");
extern unsigned char rdata_008A1EF0[] __asm__("rdata_008A1EF0");
extern unsigned char rdata_008A1F08[] __asm__("rdata_008A1F08");
extern unsigned char rdata_008A1F14[] __asm__("rdata_008A1F14");
extern unsigned char rdata_008A1F2C[] __asm__("rdata_008A1F2C");
extern unsigned char rdata_008A1F88[] __asm__("rdata_008A1F88");
extern unsigned char rdata_008A1F9C[] __asm__("rdata_008A1F9C");
extern unsigned char rdata_008A1FB8[] __asm__("rdata_008A1FB8");
extern unsigned char rdata_008A1FD0[] __asm__("rdata_008A1FD0");
extern unsigned char rdata_008A1FE0[] __asm__("rdata_008A1FE0");
extern unsigned char rdata_008A1FF4[] __asm__("rdata_008A1FF4");
extern unsigned char rdata_008A2008[] __asm__("rdata_008A2008");
extern unsigned char rdata_008A201C[] __asm__("rdata_008A201C");
extern unsigned char rdata_008A2034[] __asm__("rdata_008A2034");
extern unsigned char rdata_008A2048[] __asm__("rdata_008A2048");
extern unsigned char rdata_008A2058[] __asm__("rdata_008A2058");
extern unsigned char rdata_008A2060[] __asm__("rdata_008A2060");
extern unsigned char rdata_008A2070[] __asm__("rdata_008A2070");
extern unsigned char rdata_008A20CC[] __asm__("rdata_008A20CC");
extern unsigned char rdata_008A20EC[] __asm__("rdata_008A20EC");
extern unsigned char rdata_008A210C[] __asm__("rdata_008A210C");
extern unsigned char rdata_008A211C[] __asm__("rdata_008A211C");
extern unsigned char rdata_008A2138[] __asm__("rdata_008A2138");
extern unsigned char rdata_008A2148[] __asm__("rdata_008A2148");
extern unsigned char rdata_008A2160[] __asm__("rdata_008A2160");
extern unsigned char rdata_008A2170[] __asm__("rdata_008A2170");
extern unsigned char rdata_008A2188[] __asm__("rdata_008A2188");
extern unsigned char rdata_008A219C[] __asm__("rdata_008A219C");
extern unsigned char rdata_008A21AC[] __asm__("rdata_008A21AC");
extern unsigned char rdata_008A21BC[] __asm__("rdata_008A21BC");
extern unsigned char rdata_008A21CC[] __asm__("rdata_008A21CC");
extern unsigned char rdata_008A21DC[] __asm__("rdata_008A21DC");
extern unsigned char rdata_008A21F0[] __asm__("rdata_008A21F0");
extern unsigned char rdata_008A2200[] __asm__("rdata_008A2200");
extern unsigned char rdata_008A2210[] __asm__("rdata_008A2210");
extern unsigned char rdata_008A221C[] __asm__("rdata_008A221C");
extern unsigned char rdata_008A2228[] __asm__("rdata_008A2228");
extern unsigned char rdata_008A2238[] __asm__("rdata_008A2238");
extern unsigned char rdata_008A2248[] __asm__("rdata_008A2248");
extern unsigned char rdata_008A2268[] __asm__("rdata_008A2268");
extern unsigned char rdata_008A2278[] __asm__("rdata_008A2278");
extern unsigned char rdata_008A2288[] __asm__("rdata_008A2288");
extern unsigned char rdata_008A229C[] __asm__("rdata_008A229C");
extern unsigned char rdata_008A22AC[] __asm__("rdata_008A22AC");
extern unsigned char rdata_008A22BC[] __asm__("rdata_008A22BC");
extern unsigned char rdata_008A22CC[] __asm__("rdata_008A22CC");
extern unsigned char rdata_008A22FC[] __asm__("rdata_008A22FC");
extern unsigned char rdata_008A2314[] __asm__("rdata_008A2314");
extern unsigned char rdata_008A2324[] __asm__("rdata_008A2324");
extern unsigned char rdata_008A2330[] __asm__("rdata_008A2330");
extern unsigned char rdata_008A2340[] __asm__("rdata_008A2340");
extern unsigned char rdata_008A234C[] __asm__("rdata_008A234C");
extern unsigned char rdata_008A2384[] __asm__("rdata_008A2384");
extern unsigned char rdata_008A2398[] __asm__("rdata_008A2398");
extern unsigned char rdata_008A23B4[] __asm__("rdata_008A23B4");
extern unsigned char rdata_008A23C8[] __asm__("rdata_008A23C8");
extern unsigned char rdata_008A23E0[] __asm__("rdata_008A23E0");
extern unsigned char rdata_008A23F8[] __asm__("rdata_008A23F8");
extern unsigned char rdata_008A24A0[] __asm__("rdata_008A24A0");
extern unsigned char rdata_008A24AC[] __asm__("rdata_008A24AC");
extern unsigned char rdata_008A24C0[] __asm__("rdata_008A24C0");
extern unsigned char rdata_008A24D0[] __asm__("rdata_008A24D0");
extern unsigned char rdata_008A24DC[] __asm__("rdata_008A24DC");
extern unsigned char rdata_008A24E8[] __asm__("rdata_008A24E8");
extern unsigned char rdata_008A24F8[] __asm__("rdata_008A24F8");
extern unsigned char rdata_008A252C[] __asm__("rdata_008A252C");
extern unsigned char rdata_008A2538[] __asm__("rdata_008A2538");
extern unsigned char rdata_008A2568[] __asm__("rdata_008A2568");
extern unsigned char rdata_008A257C[] __asm__("rdata_008A257C");
extern unsigned char rdata_008A258C[] __asm__("rdata_008A258C");
extern unsigned char rdata_008A2598[] __asm__("rdata_008A2598");
extern unsigned char rdata_008A25B8[] __asm__("rdata_008A25B8");
extern unsigned char rdata_008A25D0[] __asm__("rdata_008A25D0");
extern unsigned char rdata_008A25DC[] __asm__("rdata_008A25DC");
extern unsigned char rdata_008A25E0[] __asm__("rdata_008A25E0");
extern unsigned char rdata_008A25F0[] __asm__("rdata_008A25F0");
extern unsigned char rdata_008A2604[] __asm__("rdata_008A2604");
extern unsigned char rdata_008A2624[] __asm__("rdata_008A2624");
extern unsigned char rdata_008A2630[] __asm__("rdata_008A2630");
extern unsigned char rdata_008A2648[] __asm__("rdata_008A2648");
extern unsigned char rdata_008A265C[] __asm__("rdata_008A265C");
extern unsigned char rdata_008A2674[] __asm__("rdata_008A2674");
extern unsigned char rdata_008A2684[] __asm__("rdata_008A2684");
extern unsigned char rdata_008A2694[] __asm__("rdata_008A2694");
extern unsigned char rdata_008A26BC[] __asm__("rdata_008A26BC");
extern unsigned char rdata_008A26E8[] __asm__("rdata_008A26E8");
extern unsigned char rdata_008A26F8[] __asm__("rdata_008A26F8");
extern unsigned char rdata_008A2704[] __asm__("rdata_008A2704");
extern unsigned char rdata_008A2718[] __asm__("rdata_008A2718");
extern unsigned char rdata_008A2728[] __asm__("rdata_008A2728");
extern unsigned char rdata_008A2734[] __asm__("rdata_008A2734");
extern unsigned char rdata_008A2744[] __asm__("rdata_008A2744");
extern unsigned char rdata_008A27A0[] __asm__("rdata_008A27A0");
extern unsigned char rdata_008A27A8[] __asm__("rdata_008A27A8");
extern unsigned char rdata_008A27BC[] __asm__("rdata_008A27BC");
extern unsigned char rdata_008A29B0[] __asm__("rdata_008A29B0");
extern unsigned char rdata_008A29C0[] __asm__("rdata_008A29C0");
extern unsigned char rdata_008A29D8[] __asm__("rdata_008A29D8");
extern unsigned char rdata_008A29E4[] __asm__("rdata_008A29E4");
extern unsigned char rdata_008A29F4[] __asm__("rdata_008A29F4");
extern unsigned char rdata_008A2A04[] __asm__("rdata_008A2A04");
extern unsigned char rdata_008A2A14[] __asm__("rdata_008A2A14");
extern unsigned char rdata_008A2A24[] __asm__("rdata_008A2A24");
extern unsigned char rdata_008A2A30[] __asm__("rdata_008A2A30");
extern unsigned char rdata_008A2A40[] __asm__("rdata_008A2A40");
extern unsigned char rdata_008A2A74[] __asm__("rdata_008A2A74");
extern unsigned char rdata_008A2A84[] __asm__("rdata_008A2A84");
extern unsigned char rdata_008A2A8C[] __asm__("rdata_008A2A8C");
extern unsigned char rdata_008A2A94[] __asm__("rdata_008A2A94");
extern unsigned char rdata_008A2B28[] __asm__("rdata_008A2B28");
extern unsigned char rdata_008A2B30[] __asm__("rdata_008A2B30");
extern unsigned char rdata_008A2B38[] __asm__("rdata_008A2B38");
extern unsigned char rdata_008A2B40[] __asm__("rdata_008A2B40");
extern unsigned char rdata_008A2B48[] __asm__("rdata_008A2B48");
extern unsigned char rdata_008A2B58[] __asm__("rdata_008A2B58");
extern unsigned char rdata_008A2B64[] __asm__("rdata_008A2B64");
extern unsigned char rdata_008A2B74[] __asm__("rdata_008A2B74");
extern unsigned char rdata_008A2B80[] __asm__("rdata_008A2B80");
extern unsigned char rdata_008A2BA0[] __asm__("rdata_008A2BA0");
extern unsigned char rdata_008A2BE8[] __asm__("rdata_008A2BE8");
extern unsigned char rdata_008A2C14[] __asm__("rdata_008A2C14");
extern unsigned char rdata_008A2C68[] __asm__("rdata_008A2C68");
extern unsigned char rdata_008A2C94[] __asm__("rdata_008A2C94");
extern unsigned char rdata_008A2CA4[] __asm__("rdata_008A2CA4");
extern unsigned char rdata_008A2D00[] __asm__("rdata_008A2D00");
extern unsigned char rdata_008A2D0C[] __asm__("rdata_008A2D0C");
extern unsigned char rdata_008A2D18[] __asm__("rdata_008A2D18");
extern unsigned char rdata_008A2D4C[] __asm__("rdata_008A2D4C");
extern unsigned char rdata_008A2D54[] __asm__("rdata_008A2D54");
extern unsigned char rdata_008A2D58[] __asm__("rdata_008A2D58");
extern unsigned char rdata_008A2D5C[] __asm__("rdata_008A2D5C");
extern unsigned char rdata_008A2D68[] __asm__("rdata_008A2D68");
extern unsigned char rdata_008A2D74[] __asm__("rdata_008A2D74");
extern unsigned char rdata_008A2D80[] __asm__("rdata_008A2D80");
extern unsigned char rdata_008A2D8C[] __asm__("rdata_008A2D8C");
extern unsigned char rdata_008A2D98[] __asm__("rdata_008A2D98");
extern unsigned char rdata_008A2DA4[] __asm__("rdata_008A2DA4");
extern unsigned char rdata_008A2DB8[] __asm__("rdata_008A2DB8");
extern unsigned char rdata_008A2DCC[] __asm__("rdata_008A2DCC");
extern unsigned char rdata_008A2DE0[] __asm__("rdata_008A2DE0");
extern unsigned char rdata_008A2DEC[] __asm__("rdata_008A2DEC");
extern unsigned char rdata_008A2E54[] __asm__("rdata_008A2E54");
extern unsigned char rdata_008A2E5C[] __asm__("rdata_008A2E5C");
extern unsigned char rdata_008A2E68[] __asm__("rdata_008A2E68");
extern unsigned char rdata_008A2E70[] __asm__("rdata_008A2E70");
extern unsigned char rdata_008A2E78[] __asm__("rdata_008A2E78");
extern unsigned char rdata_008A2E84[] __asm__("rdata_008A2E84");
extern unsigned char rdata_008A2E90[] __asm__("rdata_008A2E90");
extern unsigned char rdata_008A2EA0[] __asm__("rdata_008A2EA0");
extern unsigned char rdata_008A2EB8[] __asm__("rdata_008A2EB8");
extern unsigned char rdata_008A2ECC[] __asm__("rdata_008A2ECC");
extern unsigned char rdata_008A2ED8[] __asm__("rdata_008A2ED8");
extern unsigned char rdata_008A2EE0[] __asm__("rdata_008A2EE0");
extern unsigned char rdata_008A2EE8[] __asm__("rdata_008A2EE8");
extern unsigned char rdata_008A2EF8[] __asm__("rdata_008A2EF8");
extern unsigned char rdata_008A2F00[] __asm__("rdata_008A2F00");
extern unsigned char rdata_008A2F08[] __asm__("rdata_008A2F08");
extern unsigned char rdata_008A2F14[] __asm__("rdata_008A2F14");
extern unsigned char rdata_008A2F24[] __asm__("rdata_008A2F24");
extern unsigned char rdata_008A2F30[] __asm__("rdata_008A2F30");
extern unsigned char rdata_008A2F44[] __asm__("rdata_008A2F44");
extern unsigned char rdata_008A2F50[] __asm__("rdata_008A2F50");
extern unsigned char rdata_008A2F58[] __asm__("rdata_008A2F58");
extern unsigned char rdata_008A2F64[] __asm__("rdata_008A2F64");
extern unsigned char rdata_008A2F70[] __asm__("rdata_008A2F70");
extern unsigned char rdata_008A2F78[] __asm__("rdata_008A2F78");
extern unsigned char rdata_008A2F84[] __asm__("rdata_008A2F84");
extern unsigned char rdata_008A6C3C[] __asm__("rdata_008A6C3C");
extern unsigned char rdata_008A7258[] __asm__("rdata_008A7258");
extern unsigned char rdata_008A7ACC[] __asm__("rdata_008A7ACC");
extern unsigned char rdata_008A7AE4[] __asm__("rdata_008A7AE4");
extern unsigned char rdata_008A8608[] __asm__("rdata_008A8608");
extern unsigned char rdata_008A8624[] __asm__("rdata_008A8624");
extern unsigned char rdata_008A863C[] __asm__("rdata_008A863C");
extern unsigned char rdata_008A8654[] __asm__("rdata_008A8654");
extern unsigned char rdata_008A866C[] __asm__("rdata_008A866C");
extern unsigned char rdata_008A8D30[] __asm__("rdata_008A8D30");
extern unsigned char rdata_008A8D4C[] __asm__("rdata_008A8D4C");
extern unsigned char rdata_008A8DD0[] __asm__("rdata_008A8DD0");
extern unsigned char rdata_008A92A8[] __asm__("rdata_008A92A8");
extern unsigned char rdata_008ADF48[] __asm__("rdata_008ADF48");
extern unsigned char rdata_008AEBAC[] __asm__("rdata_008AEBAC");
extern unsigned char rdata_008AF5D8[] __asm__("rdata_008AF5D8");
extern unsigned char rdata_008AF5EC[] __asm__("rdata_008AF5EC");
extern unsigned char rdata_008AF5F8[] __asm__("rdata_008AF5F8");
extern unsigned char rdata_008AF604[] __asm__("rdata_008AF604");
extern unsigned char rdata_008AF610[] __asm__("rdata_008AF610");
extern unsigned char rdata_008AF61C[] __asm__("rdata_008AF61C");
extern unsigned char rdata_008AF628[] __asm__("rdata_008AF628");
extern unsigned char rdata_008AF6A0[] __asm__("rdata_008AF6A0");
extern unsigned char rdata_008AF6A8[] __asm__("rdata_008AF6A8");
extern unsigned char rdata_008AF6DC[] __asm__("rdata_008AF6DC");
extern unsigned char rdata_008AF710[] __asm__("rdata_008AF710");
extern unsigned char rdata_008AF744[] __asm__("rdata_008AF744");
extern unsigned char rdata_008AF77C[] __asm__("rdata_008AF77C");
extern unsigned char rdata_008AF7B0[] __asm__("rdata_008AF7B0");
extern unsigned char rdata_008AF7E4[] __asm__("rdata_008AF7E4");
extern unsigned char rdata_008AF818[] __asm__("rdata_008AF818");
extern unsigned char rdata_008AF84C[] __asm__("rdata_008AF84C");
extern unsigned char rdata_008AF880[] __asm__("rdata_008AF880");
extern unsigned char rdata_008AF8B4[] __asm__("rdata_008AF8B4");
extern unsigned char rdata_008AF8E8[] __asm__("rdata_008AF8E8");
extern unsigned char rdata_008AF91C[] __asm__("rdata_008AF91C");
extern unsigned char rdata_008AF950[] __asm__("rdata_008AF950");
extern unsigned char rdata_008AFEC0[] __asm__("rdata_008AFEC0");
extern unsigned char rdata_008B4C4C[] __asm__("rdata_008B4C4C");
extern unsigned char rdata_008B4C58[] __asm__("rdata_008B4C58");
extern unsigned char rdata_008B5120[] __asm__("rdata_008B5120");
extern unsigned char rdata_008B5134[] __asm__("rdata_008B5134");
extern unsigned char rdata_008B5148[] __asm__("rdata_008B5148");
extern unsigned char rdata_008B515C[] __asm__("rdata_008B515C");
extern unsigned char rdata_008B5164[] __asm__("rdata_008B5164");
extern unsigned char rdata_008B516C[] __asm__("rdata_008B516C");
extern unsigned char rdata_008B6948[] __asm__("rdata_008B6948");
extern unsigned char rdata_008B6958[] __asm__("rdata_008B6958");
extern unsigned char rdata_008B6968[] __asm__("rdata_008B6968");
extern unsigned char rdata_008B6978[] __asm__("rdata_008B6978");
extern unsigned char rdata_008B6988[] __asm__("rdata_008B6988");
extern unsigned char rdata_008B6990[] __asm__("rdata_008B6990");
extern unsigned char rdata_008B69A4[] __asm__("rdata_008B69A4");
extern unsigned char rdata_008B69D4[] __asm__("rdata_008B69D4");
extern unsigned char rdata_008B6EC0[] __asm__("rdata_008B6EC0");
extern unsigned char rdata_008B71E8[] __asm__("rdata_008B71E8");
extern unsigned char rdata_008B71F7[] __asm__("rdata_008B71F7");
extern unsigned char rdata_008B7200[] __asm__("rdata_008B7200");
extern unsigned char rdata_008B7210[] __asm__("rdata_008B7210");
extern unsigned char rdata_008B7218[] __asm__("rdata_008B7218");
extern unsigned char rdata_008B722C[] __asm__("rdata_008B722C");
extern unsigned char rdata_008B7240[] __asm__("rdata_008B7240");
extern unsigned char rdata_008B724C[] __asm__("rdata_008B724C");
extern unsigned char rdata_008B7258[] __asm__("rdata_008B7258");
extern unsigned char rdata_008B7260[] __asm__("rdata_008B7260");
extern unsigned char rdata_008B726C[] __asm__("rdata_008B726C");
extern unsigned char rdata_008B7274[] __asm__("rdata_008B7274");
extern unsigned char rdata_008B727C[] __asm__("rdata_008B727C");
extern unsigned char rdata_008B7284[] __asm__("rdata_008B7284");
extern unsigned char rdata_008B728C[] __asm__("rdata_008B728C");
extern unsigned char rdata_008B7294[] __asm__("rdata_008B7294");
extern unsigned char rdata_008B729C[] __asm__("rdata_008B729C");
extern unsigned char rdata_008B72A4[] __asm__("rdata_008B72A4");
extern unsigned char rdata_008B72AC[] __asm__("rdata_008B72AC");
extern unsigned char rdata_008B72B8[] __asm__("rdata_008B72B8");
extern unsigned char rdata_008B72D8[] __asm__("rdata_008B72D8");
extern unsigned char rdata_008B72EC[] __asm__("rdata_008B72EC");
extern unsigned char rdata_008B72F4[] __asm__("rdata_008B72F4");
extern unsigned char rdata_008B72FC[] __asm__("rdata_008B72FC");
extern unsigned char rdata_008B7304[] __asm__("rdata_008B7304");
extern unsigned char rdata_008B730C[] __asm__("rdata_008B730C");
extern unsigned char rdata_008B7314[] __asm__("rdata_008B7314");
extern unsigned char rdata_008B7328[] __asm__("rdata_008B7328");
extern unsigned char rdata_008B7334[] __asm__("rdata_008B7334");
extern unsigned char rdata_008B7348[] __asm__("rdata_008B7348");
extern unsigned char rdata_008B7358[] __asm__("rdata_008B7358");
extern unsigned char rdata_008B7368[] __asm__("rdata_008B7368");
extern unsigned char rdata_008B737C[] __asm__("rdata_008B737C");
extern unsigned char rdata_008B7390[] __asm__("rdata_008B7390");
extern unsigned char rdata_008B73A8[] __asm__("rdata_008B73A8");
extern unsigned char rdata_008B73B8[] __asm__("rdata_008B73B8");
extern unsigned char rdata_008B73C8[] __asm__("rdata_008B73C8");
extern unsigned char rdata_008B73E0[] __asm__("rdata_008B73E0");
extern unsigned char rdata_008B73F8[] __asm__("rdata_008B73F8");
extern unsigned char rdata_008B7410[] __asm__("rdata_008B7410");
extern unsigned char rdata_008B7424[] __asm__("rdata_008B7424");
extern unsigned char rdata_008B7434[] __asm__("rdata_008B7434");
extern unsigned char rdata_008B74E4[] __asm__("rdata_008B74E4");
extern unsigned char rdata_008B7500[] __asm__("rdata_008B7500");
extern unsigned char rdata_008B750C[] __asm__("rdata_008B750C");
extern unsigned char rdata_008B7518[] __asm__("rdata_008B7518");
extern unsigned char rdata_008B75A4[] __asm__("rdata_008B75A4");
extern unsigned char rdata_008B75C4[] __asm__("rdata_008B75C4");
extern unsigned char rdata_008B75E0[] __asm__("rdata_008B75E0");
extern unsigned char rdata_008B7658[] __asm__("rdata_008B7658");
extern unsigned char rdata_008B7670[] __asm__("rdata_008B7670");
extern unsigned char rdata_008B79C0[] __asm__("rdata_008B79C0");
extern unsigned char rdata_008B79EC[] __asm__("rdata_008B79EC");
extern unsigned char rdata_008B7A14[] __asm__("rdata_008B7A14");
extern unsigned char rdata_008B7A20[] __asm__("rdata_008B7A20");
extern unsigned char rdata_008B7A2C[] __asm__("rdata_008B7A2C");
extern unsigned char rdata_008B7A34[] __asm__("rdata_008B7A34");
extern unsigned char rdata_008B7A40[] __asm__("rdata_008B7A40");
extern unsigned char rdata_008B7A64[] __asm__("rdata_008B7A64");
extern unsigned char rdata_008B7A74[] __asm__("rdata_008B7A74");
extern unsigned char rdata_008B7A78[] __asm__("rdata_008B7A78");
extern unsigned char rdata_008B7A84[] __asm__("rdata_008B7A84");
extern unsigned char rdata_008B7A90[] __asm__("rdata_008B7A90");
extern unsigned char rdata_008B7AB8[] __asm__("rdata_008B7AB8");
extern unsigned char rdata_008B7AC8[] __asm__("rdata_008B7AC8");
extern unsigned char rdata_008B7AD8[] __asm__("rdata_008B7AD8");
extern unsigned char rdata_008B7AEC[] __asm__("rdata_008B7AEC");
extern unsigned char rdata_008B7AF4[] __asm__("rdata_008B7AF4");
extern unsigned char rdata_008B7B08[] __asm__("rdata_008B7B08");
extern unsigned char rdata_008B7B10[] __asm__("rdata_008B7B10");
extern unsigned char rdata_008B7B20[] __asm__("rdata_008B7B20");
extern unsigned char rdata_008B7B28[] __asm__("rdata_008B7B28");
extern unsigned char rdata_008B7B3C[] __asm__("rdata_008B7B3C");
extern unsigned char rdata_008B7B54[] __asm__("rdata_008B7B54");
extern unsigned char rdata_008B7B60[] __asm__("rdata_008B7B60");
extern unsigned char rdata_008B7B70[] __asm__("rdata_008B7B70");
extern unsigned char rdata_008B7B80[] __asm__("rdata_008B7B80");
extern unsigned char rdata_008B7B8C[] __asm__("rdata_008B7B8C");
extern unsigned char rdata_008B7B9C[] __asm__("rdata_008B7B9C");
extern unsigned char rdata_008B7BB0[] __asm__("rdata_008B7BB0");
extern unsigned char rdata_008B7BC0[] __asm__("rdata_008B7BC0");
extern unsigned char rdata_008B7BD0[] __asm__("rdata_008B7BD0");
extern unsigned char rdata_008B7BE4[] __asm__("rdata_008B7BE4");
extern unsigned char rdata_008B7BF0[] __asm__("rdata_008B7BF0");
extern unsigned char rdata_008B7BFC[] __asm__("rdata_008B7BFC");
extern unsigned char rdata_008B7C08[] __asm__("rdata_008B7C08");
extern unsigned char rdata_008B7C18[] __asm__("rdata_008B7C18");
extern unsigned char rdata_008B7C28[] __asm__("rdata_008B7C28");
extern unsigned char rdata_008B7C3C[] __asm__("rdata_008B7C3C");
extern unsigned char rdata_008B7C50[] __asm__("rdata_008B7C50");
extern unsigned char rdata_008B7C5C[] __asm__("rdata_008B7C5C");
extern unsigned char rdata_008B7C68[] __asm__("rdata_008B7C68");
extern unsigned char rdata_008B7C78[] __asm__("rdata_008B7C78");
extern unsigned char rdata_008B7C8C[] __asm__("rdata_008B7C8C");
extern unsigned char rdata_008B7C9C[] __asm__("rdata_008B7C9C");
extern unsigned char rdata_008B7CA8[] __asm__("rdata_008B7CA8");
extern unsigned char rdata_008B7CB8[] __asm__("rdata_008B7CB8");
extern unsigned char rdata_008B7CC8[] __asm__("rdata_008B7CC8");
extern unsigned char rdata_008B7CD8[] __asm__("rdata_008B7CD8");
extern unsigned char rdata_008B7CE4[] __asm__("rdata_008B7CE4");
extern unsigned char rdata_008B7CF4[] __asm__("rdata_008B7CF4");
extern unsigned char rdata_008B7D00[] __asm__("rdata_008B7D00");
extern unsigned char rdata_008B7D0C[] __asm__("rdata_008B7D0C");
extern unsigned char rdata_008B7D18[] __asm__("rdata_008B7D18");
extern unsigned char rdata_008B7D24[] __asm__("rdata_008B7D24");
extern unsigned char rdata_008B7D34[] __asm__("rdata_008B7D34");
extern unsigned char rdata_008B7D3C[] __asm__("rdata_008B7D3C");
extern unsigned char rdata_008B7D74[] __asm__("rdata_008B7D74");
extern unsigned char rdata_008B7D94[] __asm__("rdata_008B7D94");
extern unsigned char rdata_008B7DA0[] __asm__("rdata_008B7DA0");
extern unsigned char rdata_008B7DB0[] __asm__("rdata_008B7DB0");
extern unsigned char rdata_008B7DBC[] __asm__("rdata_008B7DBC");
extern unsigned char rdata_008B7DD8[] __asm__("rdata_008B7DD8");
extern unsigned char rdata_008B7DF8[] __asm__("rdata_008B7DF8");
extern unsigned char rdata_008B7E84[] __asm__("rdata_008B7E84");
extern unsigned char rdata_008B7EF8[] __asm__("rdata_008B7EF8");
extern unsigned char rdata_008B7F44[] __asm__("rdata_008B7F44");
extern unsigned char rdata_008B7F8C[] __asm__("rdata_008B7F8C");
extern unsigned char rdata_008B7FA0[] __asm__("rdata_008B7FA0");
extern unsigned char rdata_008B801C[] __asm__("rdata_008B801C");
extern unsigned char rdata_008B8034[] __asm__("rdata_008B8034");
extern unsigned char rdata_008B8044[] __asm__("rdata_008B8044");
extern unsigned char rdata_008B8054[] __asm__("rdata_008B8054");
extern unsigned char rdata_008C2714[] __asm__("rdata_008C2714");
extern unsigned char rdata_008C67D4[] __asm__("rdata_008C67D4");
extern unsigned char rdata_008C67DC[] __asm__("rdata_008C67DC");
extern unsigned char rdata_008C67EC[] __asm__("rdata_008C67EC");
extern unsigned char data_008F3220[] __asm__("data_008F3220");
extern unsigned char data_008F3224[] __asm__("data_008F3224");
extern unsigned char data_008F3228[] __asm__("data_008F3228");
extern unsigned char data_008F3254[] __asm__("data_008F3254");
extern unsigned char data_008F325C[] __asm__("data_008F325C");
extern unsigned char data_008F3260[] __asm__("data_008F3260");
extern unsigned char data_008F3264[] __asm__("data_008F3264");
extern unsigned char data_008F3268[] __asm__("data_008F3268");
extern unsigned char data_008F326C[] __asm__("data_008F326C");
extern unsigned char data_008F3274[] __asm__("data_008F3274");
extern unsigned char data_008F3278[] __asm__("data_008F3278");
extern unsigned char data_008F327C[] __asm__("data_008F327C");
extern unsigned char data_008F3280[] __asm__("data_008F3280");
extern unsigned char data_008F3284[] __asm__("data_008F3284");
extern unsigned char data_008F3288[] __asm__("data_008F3288");
extern unsigned char data_008F32B4[] __asm__("data_008F32B4");
extern unsigned char data_008F32BC[] __asm__("data_008F32BC");
extern unsigned char data_008F32FC[] __asm__("data_008F32FC");
extern unsigned char data_008F3300[] __asm__("data_008F3300");
extern unsigned char data_008F3320[] __asm__("data_008F3320");
extern unsigned char data_008F3378[] __asm__("data_008F3378");
extern unsigned char data_008F3384[] __asm__("data_008F3384");
extern unsigned char data_008F3390[] __asm__("data_008F3390");
extern unsigned char data_008F339C[] __asm__("data_008F339C");
extern unsigned char data_008F33D8[] __asm__("data_008F33D8");
extern unsigned char data_008F3738[] __asm__("data_008F3738");
extern unsigned char data_008F374C[] __asm__("data_008F374C");
extern unsigned char data_008F3750[] __asm__("data_008F3750");
extern unsigned char data_008F3790[] __asm__("data_008F3790");
extern unsigned char data_008F37D0[] __asm__("data_008F37D0");
extern unsigned char data_008F3810[] __asm__("data_008F3810");
extern unsigned char data_008F3948[] __asm__("data_008F3948");
extern unsigned char data_008F399C[] __asm__("data_008F399C");
extern unsigned char data_008F3A24[] __asm__("data_008F3A24");
extern unsigned char data_008F3AA8[] __asm__("data_008F3AA8");
extern unsigned char data_008F3AAC[] __asm__("data_008F3AAC");
extern unsigned char data_008F3AB0[] __asm__("data_008F3AB0");
extern unsigned char data_008F3C1C[] __asm__("data_008F3C1C");
extern unsigned char data_008F3C40[] __asm__("data_008F3C40");
extern unsigned char data_008F3C48[] __asm__("data_008F3C48");
extern unsigned char data_008F3C4C[] __asm__("data_008F3C4C");
extern unsigned char data_008F3C50[] __asm__("data_008F3C50");
extern unsigned char data_008F4000[] __asm__("data_008F4000");
extern unsigned char data_008F4004[] __asm__("data_008F4004");
extern unsigned char data_008F41C0[] __asm__("data_008F41C0");
extern unsigned char data_008F41C4[] __asm__("data_008F41C4");
extern unsigned char data_008F41CC[] __asm__("data_008F41CC");
extern unsigned char data_008F41F8[] __asm__("data_008F41F8");
extern unsigned char data_008F42BC[] __asm__("data_008F42BC");
extern unsigned char data_008F42C0[] __asm__("data_008F42C0");
extern unsigned char data_008F42EC[] __asm__("data_008F42EC");
extern unsigned char data_008F430C[] __asm__("data_008F430C");
extern unsigned char data_008F4310[] __asm__("data_008F4310");
extern unsigned char data_008F4314[] __asm__("data_008F4314");
extern unsigned char data_008F4318[] __asm__("data_008F4318");
extern unsigned char data_008F48E8[] __asm__("data_008F48E8");
extern unsigned char data_008F5007[] __asm__("data_008F5007");
extern unsigned char data_008F5108[] __asm__("data_008F5108");
extern unsigned char data_008F5360[] __asm__("data_008F5360");
extern unsigned char data_008F56A4[] __asm__("data_008F56A4");
extern unsigned char data_008F56C4[] __asm__("data_008F56C4");
extern unsigned char data_008F578C[] __asm__("data_008F578C");
extern unsigned char data_008F5790[] __asm__("data_008F5790");
extern unsigned char data_008F5798[] __asm__("data_008F5798");
extern unsigned char data_008F579C[] __asm__("data_008F579C");
extern unsigned char data_008F57A0[] __asm__("data_008F57A0");
extern unsigned char data_008F57A4[] __asm__("data_008F57A4");
extern unsigned char data_008F57A8[] __asm__("data_008F57A8");
extern unsigned char data_008F57AC[] __asm__("data_008F57AC");
extern unsigned char data_008F7ED4[] __asm__("data_008F7ED4");
extern unsigned char data_008F8688[] __asm__("data_008F8688");
extern unsigned char data_008F9414[] __asm__("data_008F9414");
extern unsigned char data_008F942C[] __asm__("data_008F942C");
extern unsigned char data_008FAE44[] __asm__("data_008FAE44");
extern unsigned char data_008FAE48[] __asm__("data_008FAE48");
extern unsigned char data_008FAE4C[] __asm__("data_008FAE4C");
extern unsigned char data_008FBC94[] __asm__("data_008FBC94");
extern unsigned char data_008FBD1C[] __asm__("data_008FBD1C");
extern unsigned char data_00902028[] __asm__("data_00902028");
extern unsigned char data_0090202C[] __asm__("data_0090202C");
extern unsigned char data_00902051[] __asm__("data_00902051");
extern unsigned char data_00902090[] __asm__("data_00902090");
extern unsigned char data_00904F94[] __asm__("data_00904F94");
extern unsigned char data_00905E24[] __asm__("data_00905E24");
extern unsigned char data_00905E28[] __asm__("data_00905E28");
extern unsigned char data_00905E2C[] __asm__("data_00905E2C");
extern unsigned char data_00905E30[] __asm__("data_00905E30");
extern unsigned char data_00905E34[] __asm__("data_00905E34");
extern unsigned char data_00905E38[] __asm__("data_00905E38");
extern unsigned char data_00905EA0[] __asm__("data_00905EA0");
extern unsigned char data_00905EA4[] __asm__("data_00905EA4");
extern unsigned char data_00905EA8[] __asm__("data_00905EA8");
extern unsigned char data_00905EAC[] __asm__("data_00905EAC");
extern unsigned char data_00905EB0[] __asm__("data_00905EB0");
extern unsigned char data_00905EB4[] __asm__("data_00905EB4");
extern unsigned char data_00905EB8[] __asm__("data_00905EB8");
extern unsigned char data_00905EBC[] __asm__("data_00905EBC");
extern unsigned char data_00905EC0[] __asm__("data_00905EC0");
extern unsigned char data_00905EC4[] __asm__("data_00905EC4");
extern unsigned char data_00905EC8[] __asm__("data_00905EC8");
extern unsigned char data_00905ECC[] __asm__("data_00905ECC");
extern unsigned char data_00905ED0[] __asm__("data_00905ED0");
extern unsigned char data_00905ED4[] __asm__("data_00905ED4");
extern unsigned char data_00905ED8[] __asm__("data_00905ED8");
extern unsigned char data_0090612C[] __asm__("data_0090612C");
extern unsigned char data_0090616C[] __asm__("data_0090616C");
extern unsigned char data_00906180[] __asm__("data_00906180");
extern unsigned char data_00906194[] __asm__("data_00906194");
extern unsigned char data_009061B0[] __asm__("data_009061B0");
extern unsigned char data_0090D31C[] __asm__("data_0090D31C");
extern unsigned char data_0090D324[] __asm__("data_0090D324");
extern unsigned char data_0090D328[] __asm__("data_0090D328");
extern unsigned char bss_00919DC8[] __asm__("bss_00919DC8");
extern unsigned char bss_00919E00[] __asm__("bss_00919E00");
extern unsigned char bss_0091A058[] __asm__("bss_0091A058");
extern unsigned char bss_0091C1A8[] __asm__("bss_0091C1A8");
extern unsigned char bss_0091C1AC[] __asm__("bss_0091C1AC");
extern unsigned char bss_0091C22C[] __asm__("bss_0091C22C");
extern unsigned char bss_0091C24C[] __asm__("bss_0091C24C");
extern unsigned char bss_0091C270[] __asm__("bss_0091C270");
extern unsigned char bss_0091C2B0[] __asm__("bss_0091C2B0");
extern unsigned char bss_0091C2B8[] __asm__("bss_0091C2B8");
extern unsigned char bss_0091C2F8[] __asm__("bss_0091C2F8");
extern unsigned char bss_0091C300[] __asm__("bss_0091C300");
extern unsigned char bss_0091C340[] __asm__("online_player_summary_image");
extern unsigned char bss_0091C344[] __asm__("online_player_summary_roster_match");
extern unsigned char bss_0091C348[] __asm__("online_player_summary_fields_08");
extern unsigned char bss_0091C358[] __asm__("online_player_summary_field_18");
extern unsigned char bss_0091C35C[] __asm__("online_player_summary_field_1c");
extern unsigned char bss_0091C360[] __asm__("online_player_summary_fields_20");
extern unsigned char bss_0091C368[] __asm__("online_player_summary_field_28");
extern unsigned char bss_0091C36C[] __asm__("online_player_summary_field_2c");
extern unsigned char bss_0091C370[] __asm__("online_player_summary_field_30");
extern unsigned char bss_0091C374[] __asm__("online_player_summary_fields_34");
extern unsigned char bss_0091C37C[] __asm__("online_player_summary_fields_3c");
extern unsigned char bss_0091C388[] __asm__("online_player_summary_fields_48");
extern unsigned char bss_0091C390[] __asm__("online_player_summary_fields_50");
extern unsigned char bss_0091C9C0[] __asm__("bss_0091C9C0");
extern unsigned char bss_0091CA00[] __asm__("bss_0091CA00");
extern unsigned char bss_0091CA20[] __asm__("bss_0091CA20");
extern unsigned char bss_0091CA24[] __asm__("bss_0091CA24");
extern unsigned char bss_0091CA28[] __asm__("bss_0091CA28");
extern unsigned char bss_0091CA2C[] __asm__("bss_0091CA2C");
extern unsigned char bss_0091CA30[] __asm__("bss_0091CA30");
extern unsigned char bss_0091CA34[] __asm__("bss_0091CA34");
extern unsigned char bss_0091CA35[] __asm__("bss_0091CA35");
extern unsigned char bss_0091CA38[] __asm__("bss_0091CA38");
extern unsigned char bss_0091CA3C[] __asm__("bss_0091CA3C");
extern unsigned char bss_0091CA40[] __asm__("bss_0091CA40");
extern unsigned char bss_0091CA44[] __asm__("bss_0091CA44");
extern unsigned char bss_0091CA48[] __asm__("bss_0091CA48");
extern unsigned char bss_0091CA50[] __asm__("bss_0091CA50");
extern unsigned char bss_0091CA54[] __asm__("bss_0091CA54");
extern unsigned char bss_0091CA5C[] __asm__("bss_0091CA5C");
extern unsigned char bss_0091CA64[] __asm__("bss_0091CA64");
extern unsigned char bss_0091CA65[] __asm__("bss_0091CA65");
extern unsigned char bss_0091CA68[] __asm__("bss_0091CA68");
extern unsigned char bss_0091CA6C[] __asm__("bss_0091CA6C");
extern unsigned char bss_0091CA6D[] __asm__("bss_0091CA6D");
extern unsigned char bss_0091CA6E[] __asm__("bss_0091CA6E");
extern unsigned char bss_0091CA6F[] __asm__("bss_0091CA6F");
extern unsigned char bss_0091CA70[] __asm__("bss_0091CA70");
extern unsigned char bss_0091CA71[] __asm__("bss_0091CA71");
extern unsigned char bss_0091CA74[] __asm__("bss_0091CA74");
extern unsigned char bss_0091CA78[] __asm__("bss_0091CA78");
extern unsigned char bss_0091CA7C[] __asm__("bss_0091CA7C");
extern unsigned char bss_0091CA80[] __asm__("bss_0091CA80");
extern unsigned char bss_0091CA84[] __asm__("bss_0091CA84");
extern unsigned char bss_0091CA85[] __asm__("bss_0091CA85");
extern unsigned char bss_0091CA86[] __asm__("bss_0091CA86");
extern unsigned char bss_0091CA87[] __asm__("bss_0091CA87");
extern unsigned char bss_0091CA88[] __asm__("bss_0091CA88");
extern unsigned char bss_0091CA98[] __asm__("bss_0091CA98");
extern unsigned char bss_0091CA9C[] __asm__("bss_0091CA9C");
extern unsigned char bss_0091CAA0[] __asm__("bss_0091CAA0");
extern unsigned char bss_0091CAA4[] __asm__("bss_0091CAA4");
extern unsigned char bss_0091CAA8[] __asm__("bss_0091CAA8");
extern unsigned char bss_0091CAAC[] __asm__("bss_0091CAAC");
extern unsigned char bss_0091CACC[] __asm__("bss_0091CACC");
extern unsigned char bss_0091CAD4[] __asm__("bss_0091CAD4");
extern unsigned char bss_0091CAD8[] __asm__("bss_0091CAD8");
extern unsigned char bss_0091CAE0[] __asm__("bss_0091CAE0");
extern unsigned char bss_0091CAE8[] __asm__("bss_0091CAE8");
extern unsigned char bss_0091CB08[] __asm__("bss_0091CB08");
extern unsigned char bss_0091CB0C[] __asm__("bss_0091CB0C");
extern unsigned char bss_0091CB18[] __asm__("bss_0091CB18");
extern unsigned char bss_0091CB1C[] __asm__("bss_0091CB1C");
extern unsigned char bss_0091CBA4[] __asm__("bss_0091CBA4");
extern unsigned char bss_0091CBE0[] __asm__("bss_0091CBE0");
extern unsigned char bss_0091CC14[] __asm__("bss_0091CC14");
extern unsigned char bss_0091CC24[] __asm__("bss_0091CC24");
extern unsigned char bss_0091CC28[] __asm__("bss_0091CC28");
extern unsigned char bss_0091CC38[] __asm__("bss_0091CC38");
extern unsigned char bss_0091CC5C[] __asm__("bss_0091CC5C");
extern unsigned char bss_0091CC80[] __asm__("bss_0091CC80");
extern unsigned char bss_0091CCA8[] __asm__("bss_0091CCA8");
extern unsigned char bss_0091CCAC[] __asm__("bss_0091CCAC");
extern unsigned char bss_0091CCB0[] __asm__("bss_0091CCB0");
extern unsigned char bss_0091CCB4[] __asm__("bss_0091CCB4");
extern unsigned char bss_0091CCB8[] __asm__("bss_0091CCB8");
extern unsigned char bss_0091CCBC[] __asm__("bss_0091CCBC");
extern unsigned char bss_0091CF00[] __asm__("bss_0091CF00");
extern unsigned char bss_0091CF08[] __asm__("bss_0091CF08");
extern unsigned char bss_0091CF2C[] __asm__("bss_0091CF2C");
extern unsigned char bss_0091CF30[] __asm__("bss_0091CF30");
extern unsigned char bss_0091CF34[] __asm__("bss_0091CF34");
extern unsigned char bss_0091CF40[] __asm__("bss_0091CF40");
extern unsigned char bss_0091CF41[] __asm__("bss_0091CF41");
extern unsigned char bss_0091CF44[] __asm__("bss_0091CF44");
extern unsigned char bss_0091CF48[] __asm__("bss_0091CF48");
extern unsigned char bss_0091CF4C[] __asm__("bss_0091CF4C");
extern unsigned char bss_0091CF50[] __asm__("bss_0091CF50");
extern unsigned char bss_0091CF54[] __asm__("bss_0091CF54");
extern unsigned char bss_0091CF5C[] __asm__("bss_0091CF5C");
extern unsigned char bss_0091CF64[] __asm__("bss_0091CF64");
extern unsigned char bss_0091CF6C[] __asm__("bss_0091CF6C");
extern unsigned char bss_0091CF70[] __asm__("bss_0091CF70");
extern unsigned char bss_0091CF74[] __asm__("bss_0091CF74");
extern unsigned char bss_0091CF78[] __asm__("bss_0091CF78");
extern unsigned char bss_0091CF7C[] __asm__("bss_0091CF7C");
extern unsigned char bss_0091CF80[] __asm__("bss_0091CF80");
extern unsigned char bss_0091CF84[] __asm__("bss_0091CF84");
extern unsigned char bss_0091CF88[] __asm__("bss_0091CF88");
extern unsigned char bss_0091CF98[] __asm__("bss_0091CF98");
extern unsigned char bss_0091CF9C[] __asm__("bss_0091CF9C");
extern unsigned char bss_0091CFA0[] __asm__("bss_0091CFA0");
extern unsigned char bss_0091CFA4[] __asm__("bss_0091CFA4");
extern unsigned char bss_0091CFA8[] __asm__("bss_0091CFA8");
extern unsigned char bss_0091CFAC[] __asm__("bss_0091CFAC");
extern unsigned char bss_0091CFB0[] __asm__("bss_0091CFB0");
extern unsigned char bss_0091CFB4[] __asm__("bss_0091CFB4");
extern unsigned char bss_0091CFB8[] __asm__("bss_0091CFB8");
extern unsigned char bss_0091CFB9[] __asm__("bss_0091CFB9");
extern unsigned char bss_0091D218[] __asm__("bss_0091D218");
extern unsigned char bss_0091D21C[] __asm__("bss_0091D21C");
extern unsigned char bss_0091D220[] __asm__("bss_0091D220");
extern unsigned char bss_0091D260[] __asm__("bss_0091D260");
extern unsigned char bss_0091D261[] __asm__("bss_0091D261");
extern unsigned char bss_0091D264[] __asm__("bss_0091D264");
extern unsigned char bss_0091D268[] __asm__("bss_0091D268");
extern unsigned char bss_0091D26C[] __asm__("bss_0091D26C");
extern unsigned char bss_0091D3CC[] __asm__("bss_0091D3CC");
extern unsigned char bss_0091D3D0[] __asm__("bss_0091D3D0");
extern unsigned char bss_0091D3D1[] __asm__("bss_0091D3D1");
extern unsigned char bss_0091D3D2[] __asm__("bss_0091D3D2");
extern unsigned char bss_0091D3D4[] __asm__("bss_0091D3D4");
extern unsigned char bss_0091D484[] __asm__("bss_0091D484");
extern unsigned char bss_0091D4A8[] __asm__("bss_0091D4A8");
extern unsigned char bss_0091D8D0[] __asm__("bss_0091D8D0");
extern unsigned char bss_0091D8D8[] __asm__("bss_0091D8D8");
extern unsigned char bss_0091D8EC[] __asm__("bss_0091D8EC");
extern unsigned char bss_0091D8FC[] __asm__("bss_0091D8FC");
extern unsigned char bss_0091D904[] __asm__("bss_0091D904");
extern unsigned char bss_0091D90C[] __asm__("bss_0091D90C");
extern unsigned char bss_0091D910[] __asm__("bss_0091D910");
extern unsigned char bss_0091D914[] __asm__("bss_0091D914");
extern unsigned char bss_0091DCF4[] __asm__("bss_0091DCF4");
extern unsigned char bss_0091DCF8[] __asm__("bss_0091DCF8");
extern unsigned char bss_0091DCFC[] __asm__("bss_0091DCFC");
extern unsigned char bss_0091DD00[] __asm__("bss_0091DD00");
extern unsigned char bss_0091DD04[] __asm__("bss_0091DD04");
extern unsigned char bss_0091DD08[] __asm__("bss_0091DD08");
extern unsigned char bss_0091DD0C[] __asm__("bss_0091DD0C");
extern unsigned char bss_0091DD1C[] __asm__("bss_0091DD1C");
extern unsigned char bss_0091DD2C[] __asm__("bss_0091DD2C");
extern unsigned char bss_0091DD3C[] __asm__("bss_0091DD3C");
extern unsigned char bss_0091F420[] __asm__("bss_0091F420");
extern unsigned char bss_0091F424[] __asm__("bss_0091F424");
extern unsigned char bss_0091F42C[] __asm__("bss_0091F42C");
extern unsigned char bss_009257F8[] __asm__("bss_009257F8");
extern unsigned char bss_0092609C[] __asm__("bss_0092609C");
extern unsigned char bss_009260B8[] __asm__("bss_009260B8");
extern unsigned char bss_0092612C[] __asm__("bss_0092612C");
extern unsigned char bss_00938368[] __asm__("bss_00938368");
extern unsigned char bss_0093836C[] __asm__("bss_0093836C");
extern unsigned char bss_00938370[] __asm__("bss_00938370");
extern unsigned char bss_00938374[] __asm__("bss_00938374");
extern unsigned char bss_00938378[] __asm__("bss_00938378");
extern unsigned char bss_0093837C[] __asm__("bss_0093837C");
extern unsigned char bss_00938380[] __asm__("bss_00938380");
extern unsigned char bss_00938384[] __asm__("bss_00938384");
extern unsigned char bss_00938388[] __asm__("bss_00938388");
extern unsigned char bss_0093838C[] __asm__("bss_0093838C");
extern unsigned char bss_00938390[] __asm__("bss_00938390");
extern unsigned char bss_00938394[] __asm__("bss_00938394");
extern unsigned char bss_00938398[] __asm__("bss_00938398");
extern unsigned char bss_0093DBF0[] __asm__("bss_0093DBF0");
extern unsigned char bss_0093DBF4[] __asm__("bss_0093DBF4");
extern unsigned char bss_0093DBF8[] __asm__("bss_0093DBF8");
extern unsigned char bss_0093DBFC[] __asm__("bss_0093DBFC");
extern unsigned char bss_0093DC00[] __asm__("bss_0093DC00");
extern unsigned char bss_0093DD0C[] __asm__("bss_0093DD0C");
extern unsigned char bss_0093DE10[] __asm__("bss_0093DE10");
extern unsigned char bss_0093DE14[] __asm__("bss_0093DE14");
extern unsigned char bss_0093DE18[] __asm__("bss_0093DE18");
extern unsigned char bss_0093DE1C[] __asm__("bss_0093DE1C");
extern unsigned char group_00982974[] __asm__("group_00982974");
extern unsigned char bss_00982974[] __asm__("bss_00982974");
extern unsigned char bss_00982988[] __asm__("bss_00982988");
extern unsigned char bss_00982A00[] __asm__("bss_00982A00");
extern unsigned char bss_00982A04[] __asm__("bss_00982A04");
extern unsigned char bss_00982A08[] __asm__("bss_00982A08");
extern unsigned char bss_00982A0C[] __asm__("bss_00982A0C");
extern unsigned char bss_00982A10[] __asm__("bss_00982A10");
extern unsigned char bss_00982C30[] __asm__("bss_00982C30");
extern unsigned char bss_00982C31[] __asm__("bss_00982C31");
extern unsigned char bss_00982C48[] __asm__("bss_00982C48");
extern unsigned char bss_00982C50[] __asm__("bss_00982C50");
extern unsigned char bss_00982C51[] __asm__("bss_00982C51");
extern unsigned char bss_00982C98[] __asm__("bss_00982C98");
extern unsigned char bss_00982C9C[] __asm__("bss_00982C9C");
extern unsigned char bss_00982CCC[] __asm__("bss_00982CCC");
extern unsigned char bss_00982D20[] __asm__("bss_00982D20");
extern unsigned char bss_009883C8[] __asm__("bss_009883C8");
extern unsigned char bss_009883CC[] __asm__("bss_009883CC");
extern unsigned char bss_009883D0[] __asm__("bss_009883D0");
extern unsigned char bss_009883D4[] __asm__("bss_009883D4");
extern unsigned char bss_009883D8[] __asm__("bss_009883D8");
extern unsigned char bss_009883DC[] __asm__("bss_009883DC");
extern unsigned char bss_009883E0[] __asm__("bss_009883E0");
extern unsigned char bss_009883E4[] __asm__("bss_009883E4");
extern unsigned char bss_009883E8[] __asm__("bss_009883E8");
extern unsigned char bss_009883EC[] __asm__("bss_009883EC");
extern unsigned char bss_009883F0[] __asm__("bss_009883F0");
extern unsigned char bss_009883F4[] __asm__("bss_009883F4");
extern unsigned char bss_009883F8[] __asm__("bss_009883F8");
extern unsigned char bss_009883FC[] __asm__("bss_009883FC");
extern unsigned char bss_00988400[] __asm__("bss_00988400");
extern unsigned char bss_00988404[] __asm__("bss_00988404");
extern unsigned char bss_00988408[] __asm__("bss_00988408");
extern unsigned char bss_0098840C[] __asm__("bss_0098840C");
extern unsigned char bss_00988410[] __asm__("bss_00988410");
extern unsigned char bss_00988414[] __asm__("bss_00988414");
extern unsigned char bss_00988418[] __asm__("bss_00988418");
extern unsigned char bss_0098841C[] __asm__("bss_0098841C");
extern unsigned char bss_00988420[] __asm__("bss_00988420");
extern unsigned char bss_00988424[] __asm__("bss_00988424");
extern unsigned char bss_00988428[] __asm__("bss_00988428");
extern unsigned char bss_0098842C[] __asm__("bss_0098842C");
extern unsigned char bss_00988430[] __asm__("bss_00988430");
extern unsigned char bss_00988434[] __asm__("bss_00988434");
extern unsigned char bss_00988438[] __asm__("bss_00988438");
extern unsigned char bss_009B0A84[] __asm__("bss_009B0A84");
extern unsigned char bss_009B4C08[] __asm__("bss_009B4C08");
extern unsigned char bss_009B5580[] __asm__("bss_009B5580");
extern unsigned char bss_009B92B0[] __asm__("bss_009B92B0");
extern unsigned char bss_009B93E0[] __asm__("bss_009B93E0");
extern unsigned char bss_009B9418[] __asm__("bss_009B9418");
extern unsigned char bss_009B941C[] __asm__("bss_009B941C");
extern unsigned char bss_009B9420[] __asm__("bss_009B9420");
extern unsigned char bss_009B9424[] __asm__("bss_009B9424");
extern unsigned char bss_009B9428[] __asm__("bss_009B9428");
extern unsigned char bss_009B942C[] __asm__("bss_009B942C");
extern unsigned char bss_009B9430[] __asm__("bss_009B9430");
extern unsigned char bss_009B9434[] __asm__("bss_009B9434");
extern unsigned char bss_009B9438[] __asm__("bss_009B9438");
extern unsigned char bss_009B9E3C[] __asm__("bss_009B9E3C");
extern unsigned char bss_009B9E48[] __asm__("bss_009B9E48");
extern unsigned char bss_009B9E58[] __asm__("bss_009B9E58");
extern unsigned char bss_009B9E5C[] __asm__("bss_009B9E5C");
extern unsigned char bss_009B9E5D[] __asm__("bss_009B9E5D");
extern unsigned char bss_009B9E60[] __asm__("bss_009B9E60");
extern unsigned char bss_009B9E68[] __asm__("bss_009B9E68");
extern unsigned char bss_009B9E70[] __asm__("bss_009B9E70");
extern unsigned char bss_009B9E74[] __asm__("bss_009B9E74");
extern unsigned char bss_009B9E78[] __asm__("bss_009B9E78");
extern unsigned char bss_009B9E79[] __asm__("bss_009B9E79");
extern unsigned char bss_009B9E7A[] __asm__("bss_009B9E7A");
extern unsigned char bss_009B9E7B[] __asm__("bss_009B9E7B");
extern unsigned char bss_009B9E80[] __asm__("bss_009B9E80");
extern unsigned char bss_009B9E84[] __asm__("bss_009B9E84");
extern unsigned char bss_009B9E88[] __asm__("bss_009B9E88");
extern unsigned char bss_009B9E8C[] __asm__("bss_009B9E8C");
extern unsigned char bss_009B9E8D[] __asm__("bss_009B9E8D");
extern unsigned char bss_009B9EB0[] __asm__("bss_009B9EB0");
extern unsigned char bss_009B9EB1[] __asm__("bss_009B9EB1");
extern unsigned char bss_009B9EB8[] __asm__("bss_009B9EB8");
extern unsigned char bss_009BA088[] __asm__("bss_009BA088");
extern unsigned char bss_009BA398[] __asm__("bss_009BA398");
extern unsigned char bss_009BA39C[] __asm__("bss_009BA39C");
extern unsigned char bss_009BA3A0[] __asm__("bss_009BA3A0");
extern unsigned char bss_009BA9D0[] __asm__("bss_009BA9D0");
}  // namespace raw

// The original's address of each label: the label is the address.
namespace at {
inline constexpr unsigned rdata_0089424C = 0x0089424Cu;
inline constexpr unsigned rdata_008942D8 = 0x008942D8u;
inline constexpr unsigned rdata_00899E64 = 0x00899E64u;
inline constexpr unsigned rdata_00899E68 = 0x00899E68u;
inline constexpr unsigned rdata_00899E70 = 0x00899E70u;
inline constexpr unsigned rdata_0089A250 = 0x0089A250u;
inline constexpr unsigned rdata_0089A354 = 0x0089A354u;
inline constexpr unsigned rdata_0089A358 = 0x0089A358u;
inline constexpr unsigned rdata_0089A35C = 0x0089A35Cu;
inline constexpr unsigned rdata_0089A360 = 0x0089A360u;
inline constexpr unsigned rdata_0089A490 = 0x0089A490u;
inline constexpr unsigned rdata_0089A498 = 0x0089A498u;
inline constexpr unsigned rdata_0089A4A8 = 0x0089A4A8u;
inline constexpr unsigned rdata_0089A4D0 = 0x0089A4D0u;
inline constexpr unsigned rdata_0089A65C = 0x0089A65Cu;
inline constexpr unsigned rdata_0089A678 = 0x0089A678u;
inline constexpr unsigned rdata_0089A690 = 0x0089A690u;
inline constexpr unsigned rdata_0089A6A4 = 0x0089A6A4u;
inline constexpr unsigned rdata_0089A6C0 = 0x0089A6C0u;
inline constexpr unsigned rdata_0089A6D8 = 0x0089A6D8u;
inline constexpr unsigned rdata_0089A6F0 = 0x0089A6F0u;
inline constexpr unsigned rdata_0089A708 = 0x0089A708u;
inline constexpr unsigned rdata_0089A71C = 0x0089A71Cu;
inline constexpr unsigned rdata_0089A730 = 0x0089A730u;
inline constexpr unsigned rdata_0089A744 = 0x0089A744u;
inline constexpr unsigned rdata_0089A75C = 0x0089A75Cu;
inline constexpr unsigned rdata_0089A770 = 0x0089A770u;
inline constexpr unsigned rdata_0089A784 = 0x0089A784u;
inline constexpr unsigned rdata_0089A794 = 0x0089A794u;
inline constexpr unsigned rdata_0089AA10 = 0x0089AA10u;
inline constexpr unsigned rdata_0089AAF0 = 0x0089AAF0u;
inline constexpr unsigned rdata_0089AAF8 = 0x0089AAF8u;
inline constexpr unsigned rdata_0089AB04 = 0x0089AB04u;
inline constexpr unsigned rdata_0089AB10 = 0x0089AB10u;
inline constexpr unsigned rdata_0089AB1C = 0x0089AB1Cu;
inline constexpr unsigned rdata_0089AB28 = 0x0089AB28u;
inline constexpr unsigned rdata_0089AB34 = 0x0089AB34u;
inline constexpr unsigned rdata_0089AB40 = 0x0089AB40u;
inline constexpr unsigned rdata_0089AB4C = 0x0089AB4Cu;
inline constexpr unsigned rdata_0089AB58 = 0x0089AB58u;
inline constexpr unsigned rdata_0089AB60 = 0x0089AB60u;
inline constexpr unsigned rdata_0089AB6C = 0x0089AB6Cu;
inline constexpr unsigned rdata_0089AB78 = 0x0089AB78u;
inline constexpr unsigned rdata_0089AB84 = 0x0089AB84u;
inline constexpr unsigned rdata_0089AB90 = 0x0089AB90u;
inline constexpr unsigned rdata_0089AB9C = 0x0089AB9Cu;
inline constexpr unsigned rdata_0089ABA8 = 0x0089ABA8u;
inline constexpr unsigned rdata_0089ABB4 = 0x0089ABB4u;
inline constexpr unsigned rdata_0089ABC0 = 0x0089ABC0u;
inline constexpr unsigned rdata_0089ABCC = 0x0089ABCCu;
inline constexpr unsigned rdata_0089ABD4 = 0x0089ABD4u;
inline constexpr unsigned rdata_0089ABE4 = 0x0089ABE4u;
inline constexpr unsigned rdata_0089ABEC = 0x0089ABECu;
inline constexpr unsigned rdata_0089ABF4 = 0x0089ABF4u;
inline constexpr unsigned rdata_0089ABFC = 0x0089ABFCu;
inline constexpr unsigned rdata_0089AC04 = 0x0089AC04u;
inline constexpr unsigned rdata_0089AC0C = 0x0089AC0Cu;
inline constexpr unsigned rdata_0089AC14 = 0x0089AC14u;
inline constexpr unsigned rdata_0089AC1C = 0x0089AC1Cu;
inline constexpr unsigned rdata_0089AC24 = 0x0089AC24u;
inline constexpr unsigned rdata_0089AC2C = 0x0089AC2Cu;
inline constexpr unsigned rdata_0089AC34 = 0x0089AC34u;
inline constexpr unsigned rdata_0089AC3C = 0x0089AC3Cu;
inline constexpr unsigned rdata_0089AC44 = 0x0089AC44u;
inline constexpr unsigned rdata_0089AC50 = 0x0089AC50u;
inline constexpr unsigned rdata_0089AC5C = 0x0089AC5Cu;
inline constexpr unsigned rdata_0089AC68 = 0x0089AC68u;
inline constexpr unsigned rdata_0089AC74 = 0x0089AC74u;
inline constexpr unsigned rdata_0089AC88 = 0x0089AC88u;
inline constexpr unsigned rdata_0089AC9C = 0x0089AC9Cu;
inline constexpr unsigned rdata_0089ACB0 = 0x0089ACB0u;
inline constexpr unsigned rdata_0089ACC0 = 0x0089ACC0u;
inline constexpr unsigned rdata_0089ACD0 = 0x0089ACD0u;
inline constexpr unsigned rdata_0089ACE0 = 0x0089ACE0u;
inline constexpr unsigned rdata_0089ACF0 = 0x0089ACF0u;
inline constexpr unsigned rdata_0089AD00 = 0x0089AD00u;
inline constexpr unsigned rdata_0089AD10 = 0x0089AD10u;
inline constexpr unsigned rdata_0089AD1C = 0x0089AD1Cu;
inline constexpr unsigned rdata_0089AD28 = 0x0089AD28u;
inline constexpr unsigned rdata_0089AD38 = 0x0089AD38u;
inline constexpr unsigned rdata_0089AD44 = 0x0089AD44u;
inline constexpr unsigned rdata_0089AD50 = 0x0089AD50u;
inline constexpr unsigned rdata_0089AD5C = 0x0089AD5Cu;
inline constexpr unsigned rdata_0089AD68 = 0x0089AD68u;
inline constexpr unsigned rdata_0089AD78 = 0x0089AD78u;
inline constexpr unsigned rdata_0089AD88 = 0x0089AD88u;
inline constexpr unsigned rdata_0089AD98 = 0x0089AD98u;
inline constexpr unsigned rdata_0089ADA8 = 0x0089ADA8u;
inline constexpr unsigned rdata_0089ADB8 = 0x0089ADB8u;
inline constexpr unsigned rdata_0089ADC8 = 0x0089ADC8u;
inline constexpr unsigned rdata_0089ADD8 = 0x0089ADD8u;
inline constexpr unsigned rdata_0089ADE8 = 0x0089ADE8u;
inline constexpr unsigned rdata_0089ADF4 = 0x0089ADF4u;
inline constexpr unsigned rdata_0089AE00 = 0x0089AE00u;
inline constexpr unsigned rdata_0089AE0C = 0x0089AE0Cu;
inline constexpr unsigned rdata_0089AE38 = 0x0089AE38u;
inline constexpr unsigned rdata_0089AE54 = 0x0089AE54u;
inline constexpr unsigned rdata_0089AE64 = 0x0089AE64u;
inline constexpr unsigned rdata_0089AE78 = 0x0089AE78u;
inline constexpr unsigned rdata_0089AE8C = 0x0089AE8Cu;
inline constexpr unsigned rdata_0089AEA4 = 0x0089AEA4u;
inline constexpr unsigned rdata_0089AEC4 = 0x0089AEC4u;
inline constexpr unsigned rdata_0089AEDC = 0x0089AEDCu;
inline constexpr unsigned rdata_0089AEF4 = 0x0089AEF4u;
inline constexpr unsigned rdata_0089AF0C = 0x0089AF0Cu;
inline constexpr unsigned rdata_0089AF20 = 0x0089AF20u;
inline constexpr unsigned rdata_0089AF30 = 0x0089AF30u;
inline constexpr unsigned rdata_0089AF44 = 0x0089AF44u;
inline constexpr unsigned rdata_0089AF58 = 0x0089AF58u;
inline constexpr unsigned rdata_0089AF6C = 0x0089AF6Cu;
inline constexpr unsigned rdata_0089AF84 = 0x0089AF84u;
inline constexpr unsigned rdata_0089AFA4 = 0x0089AFA4u;
inline constexpr unsigned rdata_0089AFBC = 0x0089AFBCu;
inline constexpr unsigned rdata_0089AFC8 = 0x0089AFC8u;
inline constexpr unsigned rdata_0089AFE4 = 0x0089AFE4u;
inline constexpr unsigned rdata_0089AFFC = 0x0089AFFCu;
inline constexpr unsigned rdata_0089B044 = 0x0089B044u;
inline constexpr unsigned rdata_0089B054 = 0x0089B054u;
inline constexpr unsigned rdata_0089B058 = 0x0089B058u;
inline constexpr unsigned rdata_0089B05C = 0x0089B05Cu;
inline constexpr unsigned rdata_0089B06C = 0x0089B06Cu;
inline constexpr unsigned rdata_0089B070 = 0x0089B070u;
inline constexpr unsigned rdata_0089B0D0 = 0x0089B0D0u;
inline constexpr unsigned rdata_0089B0E0 = 0x0089B0E0u;
inline constexpr unsigned rdata_0089B0F4 = 0x0089B0F4u;
inline constexpr unsigned rdata_0089B128 = 0x0089B128u;
inline constexpr unsigned rdata_0089B148 = 0x0089B148u;
inline constexpr unsigned rdata_0089B154 = 0x0089B154u;
inline constexpr unsigned rdata_0089B168 = 0x0089B168u;
inline constexpr unsigned rdata_0089B188 = 0x0089B188u;
inline constexpr unsigned rdata_0089B198 = 0x0089B198u;
inline constexpr unsigned rdata_0089B1AC = 0x0089B1ACu;
inline constexpr unsigned rdata_0089B1BC = 0x0089B1BCu;
inline constexpr unsigned rdata_0089B1D0 = 0x0089B1D0u;
inline constexpr unsigned rdata_0089B1DC = 0x0089B1DCu;
inline constexpr unsigned rdata_0089B1F0 = 0x0089B1F0u;
inline constexpr unsigned rdata_0089B1FC = 0x0089B1FCu;
inline constexpr unsigned rdata_0089B208 = 0x0089B208u;
inline constexpr unsigned rdata_0089B230 = 0x0089B230u;
inline constexpr unsigned rdata_0089B2AC = 0x0089B2ACu;
inline constexpr unsigned rdata_0089B2C8 = 0x0089B2C8u;
inline constexpr unsigned rdata_0089B2D8 = 0x0089B2D8u;
inline constexpr unsigned rdata_0089B2E4 = 0x0089B2E4u;
inline constexpr unsigned rdata_0089B2F8 = 0x0089B2F8u;
inline constexpr unsigned rdata_0089B304 = 0x0089B304u;
inline constexpr unsigned rdata_0089B310 = 0x0089B310u;
inline constexpr unsigned rdata_0089B32C = 0x0089B32Cu;
inline constexpr unsigned rdata_0089B370 = 0x0089B370u;
inline constexpr unsigned rdata_0089B438 = 0x0089B438u;
inline constexpr unsigned rdata_0089B4B8 = 0x0089B4B8u;
inline constexpr unsigned rdata_0089B4D8 = 0x0089B4D8u;
inline constexpr unsigned rdata_0089B4F8 = 0x0089B4F8u;
inline constexpr unsigned rdata_0089B52C = 0x0089B52Cu;
inline constexpr unsigned rdata_0089B558 = 0x0089B558u;
inline constexpr unsigned rdata_0089B580 = 0x0089B580u;
inline constexpr unsigned rdata_0089B5A4 = 0x0089B5A4u;
inline constexpr unsigned rdata_0089B5AC = 0x0089B5ACu;
inline constexpr unsigned rdata_0089B5B4 = 0x0089B5B4u;
inline constexpr unsigned rdata_0089B5BC = 0x0089B5BCu;
inline constexpr unsigned rdata_0089B5C4 = 0x0089B5C4u;
inline constexpr unsigned rdata_0089B5D8 = 0x0089B5D8u;
inline constexpr unsigned rdata_0089B5E4 = 0x0089B5E4u;
inline constexpr unsigned rdata_0089B5FC = 0x0089B5FCu;
inline constexpr unsigned rdata_0089B608 = 0x0089B608u;
inline constexpr unsigned rdata_0089B61C = 0x0089B61Cu;
inline constexpr unsigned rdata_0089B660 = 0x0089B660u;
inline constexpr unsigned rdata_0089B6A8 = 0x0089B6A8u;
inline constexpr unsigned rdata_0089B6E0 = 0x0089B6E0u;
inline constexpr unsigned rdata_0089B6F8 = 0x0089B6F8u;
inline constexpr unsigned rdata_0089B708 = 0x0089B708u;
inline constexpr unsigned rdata_0089B714 = 0x0089B714u;
inline constexpr unsigned rdata_0089B720 = 0x0089B720u;
inline constexpr unsigned rdata_0089B72C = 0x0089B72Cu;
inline constexpr unsigned rdata_0089B740 = 0x0089B740u;
inline constexpr unsigned rdata_0089B74C = 0x0089B74Cu;
inline constexpr unsigned rdata_0089B758 = 0x0089B758u;
inline constexpr unsigned rdata_0089B760 = 0x0089B760u;
inline constexpr unsigned rdata_0089B778 = 0x0089B778u;
inline constexpr unsigned rdata_0089B788 = 0x0089B788u;
inline constexpr unsigned rdata_0089B798 = 0x0089B798u;
inline constexpr unsigned rdata_0089B7A0 = 0x0089B7A0u;
inline constexpr unsigned rdata_0089B810 = 0x0089B810u;
inline constexpr unsigned rdata_0089B81C = 0x0089B81Cu;
inline constexpr unsigned rdata_0089B838 = 0x0089B838u;
inline constexpr unsigned rdata_0089B854 = 0x0089B854u;
inline constexpr unsigned rdata_0089B868 = 0x0089B868u;
inline constexpr unsigned rdata_0089B86C = 0x0089B86Cu;
inline constexpr unsigned rdata_0089B880 = 0x0089B880u;
inline constexpr unsigned rdata_0089B890 = 0x0089B890u;
inline constexpr unsigned rdata_0089C294 = 0x0089C294u;
inline constexpr unsigned rdata_0089C2D4 = 0x0089C2D4u;
inline constexpr unsigned rdata_0089C308 = 0x0089C308u;
inline constexpr unsigned rdata_0089C320 = 0x0089C320u;
inline constexpr unsigned rdata_0089C32C = 0x0089C32Cu;
inline constexpr unsigned rdata_0089C334 = 0x0089C334u;
inline constexpr unsigned rdata_0089C3A4 = 0x0089C3A4u;
inline constexpr unsigned rdata_0089C3CC = 0x0089C3CCu;
inline constexpr unsigned rdata_0089C3E4 = 0x0089C3E4u;
inline constexpr unsigned rdata_0089C3F8 = 0x0089C3F8u;
inline constexpr unsigned rdata_0089C408 = 0x0089C408u;
inline constexpr unsigned rdata_0089C40C = 0x0089C40Cu;
inline constexpr unsigned rdata_0089C428 = 0x0089C428u;
inline constexpr unsigned rdata_0089C480 = 0x0089C480u;
inline constexpr unsigned rdata_0089C4C4 = 0x0089C4C4u;
inline constexpr unsigned rdata_0089C4FC = 0x0089C4FCu;
inline constexpr unsigned rdata_0089C520 = 0x0089C520u;
inline constexpr unsigned rdata_0089C598 = 0x0089C598u;
inline constexpr unsigned rdata_0089C5CC = 0x0089C5CCu;
inline constexpr unsigned rdata_0089C5F4 = 0x0089C5F4u;
inline constexpr unsigned rdata_0089C69C = 0x0089C69Cu;
inline constexpr unsigned rdata_0089C6A4 = 0x0089C6A4u;
inline constexpr unsigned rdata_0089C76C = 0x0089C76Cu;
inline constexpr unsigned rdata_0089C84C = 0x0089C84Cu;
inline constexpr unsigned rdata_0089C858 = 0x0089C858u;
inline constexpr unsigned rdata_0089C8E0 = 0x0089C8E0u;
inline constexpr unsigned rdata_0089C9A4 = 0x0089C9A4u;
inline constexpr unsigned rdata_0089C9EC = 0x0089C9ECu;
inline constexpr unsigned rdata_0089CA38 = 0x0089CA38u;
inline constexpr unsigned rdata_0089CA70 = 0x0089CA70u;
inline constexpr unsigned rdata_0089CA9C = 0x0089CA9Cu;
inline constexpr unsigned rdata_0089CAA0 = 0x0089CAA0u;
inline constexpr unsigned rdata_0089CBF0 = 0x0089CBF0u;
inline constexpr unsigned rdata_0089CC18 = 0x0089CC18u;
inline constexpr unsigned rdata_0089CC28 = 0x0089CC28u;
inline constexpr unsigned rdata_0089CC40 = 0x0089CC40u;
inline constexpr unsigned rdata_0089CC5C = 0x0089CC5Cu;
inline constexpr unsigned rdata_0089CC68 = 0x0089CC68u;
inline constexpr unsigned rdata_0089CC78 = 0x0089CC78u;
inline constexpr unsigned rdata_0089CCA0 = 0x0089CCA0u;
inline constexpr unsigned rdata_0089CCB8 = 0x0089CCB8u;
inline constexpr unsigned rdata_0089CCE0 = 0x0089CCE0u;
inline constexpr unsigned rdata_0089CD24 = 0x0089CD24u;
inline constexpr unsigned rdata_0089CD49 = 0x0089CD49u;
inline constexpr unsigned rdata_0089CD50 = 0x0089CD50u;
inline constexpr unsigned rdata_0089CD58 = 0x0089CD58u;
inline constexpr unsigned rdata_0089CD6C = 0x0089CD6Cu;
inline constexpr unsigned rdata_0089CDC8 = 0x0089CDC8u;
inline constexpr unsigned rdata_0089CDE0 = 0x0089CDE0u;
inline constexpr unsigned rdata_0089CE1C = 0x0089CE1Cu;
inline constexpr unsigned rdata_0089CE30 = 0x0089CE30u;
inline constexpr unsigned rdata_0089CE44 = 0x0089CE44u;
inline constexpr unsigned rdata_0089CE50 = 0x0089CE50u;
inline constexpr unsigned rdata_0089CE68 = 0x0089CE68u;
inline constexpr unsigned rdata_0089CE80 = 0x0089CE80u;
inline constexpr unsigned rdata_0089CE88 = 0x0089CE88u;
inline constexpr unsigned rdata_0089CEA0 = 0x0089CEA0u;
inline constexpr unsigned rdata_0089CEB8 = 0x0089CEB8u;
inline constexpr unsigned rdata_0089CED0 = 0x0089CED0u;
inline constexpr unsigned rdata_0089CEF4 = 0x0089CEF4u;
inline constexpr unsigned rdata_0089CF60 = 0x0089CF60u;
inline constexpr unsigned rdata_0089D204 = 0x0089D204u;
inline constexpr unsigned rdata_0089D250 = 0x0089D250u;
inline constexpr unsigned rdata_0089D260 = 0x0089D260u;
inline constexpr unsigned rdata_0089D26C = 0x0089D26Cu;
inline constexpr unsigned rdata_0089D27C = 0x0089D27Cu;
inline constexpr unsigned rdata_0089D288 = 0x0089D288u;
inline constexpr unsigned rdata_0089D33C = 0x0089D33Cu;
inline constexpr unsigned rdata_0089D344 = 0x0089D344u;
inline constexpr unsigned rdata_0089D368 = 0x0089D368u;
inline constexpr unsigned rdata_0089D370 = 0x0089D370u;
inline constexpr unsigned rdata_0089D384 = 0x0089D384u;
inline constexpr unsigned rdata_0089D398 = 0x0089D398u;
inline constexpr unsigned rdata_0089D3A0 = 0x0089D3A0u;
inline constexpr unsigned rdata_0089D3B8 = 0x0089D3B8u;
inline constexpr unsigned rdata_0089D3C8 = 0x0089D3C8u;
inline constexpr unsigned rdata_0089D3D8 = 0x0089D3D8u;
inline constexpr unsigned rdata_0089D3E8 = 0x0089D3E8u;
inline constexpr unsigned rdata_0089D3F8 = 0x0089D3F8u;
inline constexpr unsigned rdata_0089D408 = 0x0089D408u;
inline constexpr unsigned rdata_0089D464 = 0x0089D464u;
inline constexpr unsigned rdata_0089D470 = 0x0089D470u;
inline constexpr unsigned rdata_0089D47C = 0x0089D47Cu;
inline constexpr unsigned rdata_0089D488 = 0x0089D488u;
inline constexpr unsigned rdata_0089D494 = 0x0089D494u;
inline constexpr unsigned rdata_0089D4A0 = 0x0089D4A0u;
inline constexpr unsigned rdata_0089D4AC = 0x0089D4ACu;
inline constexpr unsigned rdata_0089D4CC = 0x0089D4CCu;
inline constexpr unsigned rdata_0089D4D8 = 0x0089D4D8u;
inline constexpr unsigned rdata_0089D4E8 = 0x0089D4E8u;
inline constexpr unsigned rdata_0089D4F8 = 0x0089D4F8u;
inline constexpr unsigned rdata_0089D510 = 0x0089D510u;
inline constexpr unsigned rdata_0089D520 = 0x0089D520u;
inline constexpr unsigned rdata_0089D534 = 0x0089D534u;
inline constexpr unsigned rdata_0089D544 = 0x0089D544u;
inline constexpr unsigned rdata_0089D568 = 0x0089D568u;
inline constexpr unsigned rdata_0089D584 = 0x0089D584u;
inline constexpr unsigned rdata_0089D6E8 = 0x0089D6E8u;
inline constexpr unsigned rdata_0089D6F0 = 0x0089D6F0u;
inline constexpr unsigned rdata_0089D70C = 0x0089D70Cu;
inline constexpr unsigned rdata_0089D728 = 0x0089D728u;
inline constexpr unsigned rdata_0089D768 = 0x0089D768u;
inline constexpr unsigned rdata_0089D7C4 = 0x0089D7C4u;
inline constexpr unsigned rdata_0089D7D0 = 0x0089D7D0u;
inline constexpr unsigned rdata_0089D7E4 = 0x0089D7E4u;
inline constexpr unsigned rdata_0089D7EC = 0x0089D7ECu;
inline constexpr unsigned rdata_0089D7FC = 0x0089D7FCu;
inline constexpr unsigned rdata_0089D80C = 0x0089D80Cu;
inline constexpr unsigned rdata_0089D82C = 0x0089D82Cu;
inline constexpr unsigned rdata_0089D848 = 0x0089D848u;
inline constexpr unsigned rdata_0089D864 = 0x0089D864u;
inline constexpr unsigned rdata_0089D880 = 0x0089D880u;
inline constexpr unsigned rdata_0089D890 = 0x0089D890u;
inline constexpr unsigned rdata_0089D89C = 0x0089D89Cu;
inline constexpr unsigned rdata_0089D8A4 = 0x0089D8A4u;
inline constexpr unsigned rdata_0089D8B0 = 0x0089D8B0u;
inline constexpr unsigned rdata_0089D8C0 = 0x0089D8C0u;
inline constexpr unsigned rdata_0089D8E8 = 0x0089D8E8u;
inline constexpr unsigned rdata_0089D8F8 = 0x0089D8F8u;
inline constexpr unsigned rdata_0089D924 = 0x0089D924u;
inline constexpr unsigned rdata_0089D938 = 0x0089D938u;
inline constexpr unsigned rdata_0089D94C = 0x0089D94Cu;
inline constexpr unsigned rdata_0089D960 = 0x0089D960u;
inline constexpr unsigned rdata_0089D970 = 0x0089D970u;
inline constexpr unsigned rdata_0089D984 = 0x0089D984u;
inline constexpr unsigned rdata_0089D9A8 = 0x0089D9A8u;
inline constexpr unsigned rdata_0089D9BC = 0x0089D9BCu;
inline constexpr unsigned rdata_0089DA14 = 0x0089DA14u;
inline constexpr unsigned rdata_0089DA20 = 0x0089DA20u;
inline constexpr unsigned rdata_0089DA2C = 0x0089DA2Cu;
inline constexpr unsigned rdata_0089DA38 = 0x0089DA38u;
inline constexpr unsigned rdata_0089DA50 = 0x0089DA50u;
inline constexpr unsigned rdata_0089DA84 = 0x0089DA84u;
inline constexpr unsigned rdata_0089DA8C = 0x0089DA8Cu;
inline constexpr unsigned rdata_0089DAA8 = 0x0089DAA8u;
inline constexpr unsigned rdata_0089DAC4 = 0x0089DAC4u;
inline constexpr unsigned rdata_0089DAE0 = 0x0089DAE0u;
inline constexpr unsigned rdata_0089DAF8 = 0x0089DAF8u;
inline constexpr unsigned rdata_0089DB0C = 0x0089DB0Cu;
inline constexpr unsigned rdata_0089DB18 = 0x0089DB18u;
inline constexpr unsigned rdata_0089DB24 = 0x0089DB24u;
inline constexpr unsigned rdata_0089DB38 = 0x0089DB38u;
inline constexpr unsigned rdata_0089DB84 = 0x0089DB84u;
inline constexpr unsigned rdata_0089DBA0 = 0x0089DBA0u;
inline constexpr unsigned rdata_0089DBB0 = 0x0089DBB0u;
inline constexpr unsigned rdata_0089DBC8 = 0x0089DBC8u;
inline constexpr unsigned rdata_0089DBD8 = 0x0089DBD8u;
inline constexpr unsigned rdata_0089DBE8 = 0x0089DBE8u;
inline constexpr unsigned rdata_0089DC0C = 0x0089DC0Cu;
inline constexpr unsigned rdata_0089DC18 = 0x0089DC18u;
inline constexpr unsigned rdata_0089DC34 = 0x0089DC34u;
inline constexpr unsigned rdata_0089DC44 = 0x0089DC44u;
inline constexpr unsigned rdata_0089DC58 = 0x0089DC58u;
inline constexpr unsigned rdata_0089DC98 = 0x0089DC98u;
inline constexpr unsigned rdata_0089DCAC = 0x0089DCACu;
inline constexpr unsigned rdata_0089DCBC = 0x0089DCBCu;
inline constexpr unsigned rdata_0089DCD4 = 0x0089DCD4u;
inline constexpr unsigned rdata_0089DCE8 = 0x0089DCE8u;
inline constexpr unsigned rdata_0089DD1C = 0x0089DD1Cu;
inline constexpr unsigned rdata_0089DD30 = 0x0089DD30u;
inline constexpr unsigned rdata_0089DD40 = 0x0089DD40u;
inline constexpr unsigned rdata_0089DD50 = 0x0089DD50u;
inline constexpr unsigned rdata_0089DD60 = 0x0089DD60u;
inline constexpr unsigned rdata_0089DD6C = 0x0089DD6Cu;
inline constexpr unsigned rdata_0089DDA4 = 0x0089DDA4u;
inline constexpr unsigned rdata_0089DDB4 = 0x0089DDB4u;
inline constexpr unsigned rdata_0089DDCC = 0x0089DDCCu;
inline constexpr unsigned rdata_0089DDF4 = 0x0089DDF4u;
inline constexpr unsigned rdata_0089DE08 = 0x0089DE08u;
inline constexpr unsigned rdata_0089DE18 = 0x0089DE18u;
inline constexpr unsigned rdata_0089DEB8 = 0x0089DEB8u;
inline constexpr unsigned rdata_0089DEC8 = 0x0089DEC8u;
inline constexpr unsigned rdata_0089DED4 = 0x0089DED4u;
inline constexpr unsigned rdata_0089DEEC = 0x0089DEECu;
inline constexpr unsigned rdata_0089DF90 = 0x0089DF90u;
inline constexpr unsigned rdata_0089DFA0 = 0x0089DFA0u;
inline constexpr unsigned rdata_0089DFA4 = 0x0089DFA4u;
inline constexpr unsigned rdata_0089DFB0 = 0x0089DFB0u;
inline constexpr unsigned rdata_0089DFBC = 0x0089DFBCu;
inline constexpr unsigned rdata_0089DFD0 = 0x0089DFD0u;
inline constexpr unsigned rdata_0089DFDC = 0x0089DFDCu;
inline constexpr unsigned rdata_0089DFE4 = 0x0089DFE4u;
inline constexpr unsigned rdata_0089DFF8 = 0x0089DFF8u;
inline constexpr unsigned rdata_0089E008 = 0x0089E008u;
inline constexpr unsigned rdata_0089E024 = 0x0089E024u;
inline constexpr unsigned rdata_0089E084 = 0x0089E084u;
inline constexpr unsigned rdata_0089E08C = 0x0089E08Cu;
inline constexpr unsigned rdata_0089E098 = 0x0089E098u;
inline constexpr unsigned rdata_0089E0A4 = 0x0089E0A4u;
inline constexpr unsigned rdata_0089E0B0 = 0x0089E0B0u;
inline constexpr unsigned rdata_0089E0B8 = 0x0089E0B8u;
inline constexpr unsigned rdata_0089E0C4 = 0x0089E0C4u;
inline constexpr unsigned rdata_0089E134 = 0x0089E134u;
inline constexpr unsigned rdata_0089E158 = 0x0089E158u;
inline constexpr unsigned rdata_0089E16C = 0x0089E16Cu;
inline constexpr unsigned rdata_0089E194 = 0x0089E194u;
inline constexpr unsigned rdata_0089E1A4 = 0x0089E1A4u;
inline constexpr unsigned rdata_0089E1B0 = 0x0089E1B0u;
inline constexpr unsigned rdata_0089E1C4 = 0x0089E1C4u;
inline constexpr unsigned rdata_0089E1D4 = 0x0089E1D4u;
inline constexpr unsigned rdata_0089E1E8 = 0x0089E1E8u;
inline constexpr unsigned rdata_0089E1F4 = 0x0089E1F4u;
inline constexpr unsigned rdata_0089E1FC = 0x0089E1FCu;
inline constexpr unsigned rdata_0089E20C = 0x0089E20Cu;
inline constexpr unsigned rdata_0089E21C = 0x0089E21Cu;
inline constexpr unsigned rdata_0089E234 = 0x0089E234u;
inline constexpr unsigned rdata_0089E244 = 0x0089E244u;
inline constexpr unsigned rdata_0089E258 = 0x0089E258u;
inline constexpr unsigned rdata_0089E27C = 0x0089E27Cu;
inline constexpr unsigned rdata_0089E284 = 0x0089E284u;
inline constexpr unsigned rdata_0089E29C = 0x0089E29Cu;
inline constexpr unsigned rdata_0089E2AC = 0x0089E2ACu;
inline constexpr unsigned rdata_0089E2E8 = 0x0089E2E8u;
inline constexpr unsigned rdata_0089E2F8 = 0x0089E2F8u;
inline constexpr unsigned rdata_0089E308 = 0x0089E308u;
inline constexpr unsigned rdata_0089E318 = 0x0089E318u;
inline constexpr unsigned rdata_0089E328 = 0x0089E328u;
inline constexpr unsigned rdata_0089E338 = 0x0089E338u;
inline constexpr unsigned rdata_0089E348 = 0x0089E348u;
inline constexpr unsigned rdata_0089E358 = 0x0089E358u;
inline constexpr unsigned rdata_0089E360 = 0x0089E360u;
inline constexpr unsigned rdata_0089E36C = 0x0089E36Cu;
inline constexpr unsigned rdata_0089E378 = 0x0089E378u;
inline constexpr unsigned rdata_0089E384 = 0x0089E384u;
inline constexpr unsigned rdata_0089E398 = 0x0089E398u;
inline constexpr unsigned rdata_0089E3C4 = 0x0089E3C4u;
inline constexpr unsigned rdata_0089E3DC = 0x0089E3DCu;
inline constexpr unsigned rdata_0089E3E8 = 0x0089E3E8u;
inline constexpr unsigned rdata_0089E3EC = 0x0089E3ECu;
inline constexpr unsigned rdata_0089E418 = 0x0089E418u;
inline constexpr unsigned rdata_0089E43C = 0x0089E43Cu;
inline constexpr unsigned rdata_0089E444 = 0x0089E444u;
inline constexpr unsigned rdata_0089E44C = 0x0089E44Cu;
inline constexpr unsigned rdata_0089E458 = 0x0089E458u;
inline constexpr unsigned rdata_0089E464 = 0x0089E464u;
inline constexpr unsigned rdata_0089E46C = 0x0089E46Cu;
inline constexpr unsigned rdata_0089E474 = 0x0089E474u;
inline constexpr unsigned rdata_0089E490 = 0x0089E490u;
inline constexpr unsigned rdata_0089E4AC = 0x0089E4ACu;
inline constexpr unsigned rdata_0089E52C = 0x0089E52Cu;
inline constexpr unsigned rdata_0089E540 = 0x0089E540u;
inline constexpr unsigned rdata_0089E55C = 0x0089E55Cu;
inline constexpr unsigned rdata_0089E568 = 0x0089E568u;
inline constexpr unsigned rdata_0089E580 = 0x0089E580u;
inline constexpr unsigned rdata_0089E58C = 0x0089E58Cu;
inline constexpr unsigned rdata_0089E5F0 = 0x0089E5F0u;
inline constexpr unsigned rdata_0089E600 = 0x0089E600u;
inline constexpr unsigned rdata_0089E610 = 0x0089E610u;
inline constexpr unsigned rdata_0089E624 = 0x0089E624u;
inline constexpr unsigned rdata_0089E650 = 0x0089E650u;
inline constexpr unsigned rdata_0089E6C0 = 0x0089E6C0u;
inline constexpr unsigned rdata_0089E6C8 = 0x0089E6C8u;
inline constexpr unsigned rdata_0089E6D4 = 0x0089E6D4u;
inline constexpr unsigned rdata_0089E6E4 = 0x0089E6E4u;
inline constexpr unsigned rdata_0089E710 = 0x0089E710u;
inline constexpr unsigned rdata_0089E71C = 0x0089E71Cu;
inline constexpr unsigned rdata_0089E724 = 0x0089E724u;
inline constexpr unsigned rdata_0089E730 = 0x0089E730u;
inline constexpr unsigned rdata_0089E740 = 0x0089E740u;
inline constexpr unsigned rdata_0089E790 = 0x0089E790u;
inline constexpr unsigned rdata_0089E7A0 = 0x0089E7A0u;
inline constexpr unsigned rdata_0089E7C8 = 0x0089E7C8u;
inline constexpr unsigned rdata_0089E7EC = 0x0089E7ECu;
inline constexpr unsigned rdata_0089E868 = 0x0089E868u;
inline constexpr unsigned rdata_0089E898 = 0x0089E898u;
inline constexpr unsigned rdata_0089E8AC = 0x0089E8ACu;
inline constexpr unsigned rdata_0089E8B8 = 0x0089E8B8u;
inline constexpr unsigned rdata_0089E8E4 = 0x0089E8E4u;
inline constexpr unsigned rdata_0089E914 = 0x0089E914u;
inline constexpr unsigned rdata_0089E930 = 0x0089E930u;
inline constexpr unsigned rdata_0089E940 = 0x0089E940u;
inline constexpr unsigned rdata_0089E954 = 0x0089E954u;
inline constexpr unsigned rdata_0089E960 = 0x0089E960u;
inline constexpr unsigned rdata_0089E96C = 0x0089E96Cu;
inline constexpr unsigned rdata_0089E978 = 0x0089E978u;
inline constexpr unsigned rdata_0089E980 = 0x0089E980u;
inline constexpr unsigned rdata_0089E9A0 = 0x0089E9A0u;
inline constexpr unsigned rdata_0089E9EC = 0x0089E9ECu;
inline constexpr unsigned rdata_0089EA18 = 0x0089EA18u;
inline constexpr unsigned rdata_0089EA20 = 0x0089EA20u;
inline constexpr unsigned rdata_0089EA34 = 0x0089EA34u;
inline constexpr unsigned rdata_0089EA44 = 0x0089EA44u;
inline constexpr unsigned rdata_0089EA58 = 0x0089EA58u;
inline constexpr unsigned rdata_0089EA70 = 0x0089EA70u;
inline constexpr unsigned rdata_0089EA94 = 0x0089EA94u;
inline constexpr unsigned rdata_0089EAD4 = 0x0089EAD4u;
inline constexpr unsigned rdata_0089EAE8 = 0x0089EAE8u;
inline constexpr unsigned rdata_0089EB04 = 0x0089EB04u;
inline constexpr unsigned rdata_0089EB30 = 0x0089EB30u;
inline constexpr unsigned rdata_0089EB50 = 0x0089EB50u;
inline constexpr unsigned rdata_0089EB68 = 0x0089EB68u;
inline constexpr unsigned rdata_0089EB80 = 0x0089EB80u;
inline constexpr unsigned rdata_0089EB90 = 0x0089EB90u;
inline constexpr unsigned rdata_0089EB98 = 0x0089EB98u;
inline constexpr unsigned rdata_0089EBA0 = 0x0089EBA0u;
inline constexpr unsigned rdata_0089EBB8 = 0x0089EBB8u;
inline constexpr unsigned rdata_0089EBC0 = 0x0089EBC0u;
inline constexpr unsigned rdata_0089EBEC = 0x0089EBECu;
inline constexpr unsigned rdata_0089EC24 = 0x0089EC24u;
inline constexpr unsigned rdata_0089EC4C = 0x0089EC4Cu;
inline constexpr unsigned rdata_0089EC54 = 0x0089EC54u;
inline constexpr unsigned rdata_0089EC68 = 0x0089EC68u;
inline constexpr unsigned rdata_0089EC98 = 0x0089EC98u;
inline constexpr unsigned rdata_0089ECAC = 0x0089ECACu;
inline constexpr unsigned rdata_0089ECDC = 0x0089ECDCu;
inline constexpr unsigned rdata_0089ECE8 = 0x0089ECE8u;
inline constexpr unsigned rdata_0089ED50 = 0x0089ED50u;
inline constexpr unsigned rdata_0089ED8C = 0x0089ED8Cu;
inline constexpr unsigned rdata_0089EDD0 = 0x0089EDD0u;
inline constexpr unsigned rdata_0089EDEC = 0x0089EDECu;
inline constexpr unsigned rdata_0089EE00 = 0x0089EE00u;
inline constexpr unsigned rdata_0089EE14 = 0x0089EE14u;
inline constexpr unsigned rdata_0089EE24 = 0x0089EE24u;
inline constexpr unsigned rdata_0089EE38 = 0x0089EE38u;
inline constexpr unsigned rdata_0089EE4C = 0x0089EE4Cu;
inline constexpr unsigned rdata_0089EE60 = 0x0089EE60u;
inline constexpr unsigned rdata_0089EE78 = 0x0089EE78u;
inline constexpr unsigned rdata_0089EE90 = 0x0089EE90u;
inline constexpr unsigned rdata_0089EED0 = 0x0089EED0u;
inline constexpr unsigned rdata_0089EF34 = 0x0089EF34u;
inline constexpr unsigned rdata_0089EF48 = 0x0089EF48u;
inline constexpr unsigned rdata_0089EF64 = 0x0089EF64u;
inline constexpr unsigned rdata_0089EF80 = 0x0089EF80u;
inline constexpr unsigned rdata_0089EF98 = 0x0089EF98u;
inline constexpr unsigned rdata_0089EFAC = 0x0089EFACu;
inline constexpr unsigned rdata_0089EFC0 = 0x0089EFC0u;
inline constexpr unsigned rdata_0089EFD4 = 0x0089EFD4u;
inline constexpr unsigned rdata_0089EFD8 = 0x0089EFD8u;
inline constexpr unsigned rdata_0089F008 = 0x0089F008u;
inline constexpr unsigned rdata_0089F044 = 0x0089F044u;
inline constexpr unsigned rdata_0089F054 = 0x0089F054u;
inline constexpr unsigned rdata_0089F064 = 0x0089F064u;
inline constexpr unsigned rdata_0089F098 = 0x0089F098u;
inline constexpr unsigned rdata_0089F0B4 = 0x0089F0B4u;
inline constexpr unsigned rdata_0089F0D0 = 0x0089F0D0u;
inline constexpr unsigned rdata_0089F0EC = 0x0089F0ECu;
inline constexpr unsigned rdata_0089F108 = 0x0089F108u;
inline constexpr unsigned rdata_0089F124 = 0x0089F124u;
inline constexpr unsigned rdata_0089F170 = 0x0089F170u;
inline constexpr unsigned rdata_0089F198 = 0x0089F198u;
inline constexpr unsigned rdata_0089F1B4 = 0x0089F1B4u;
inline constexpr unsigned rdata_0089F248 = 0x0089F248u;
inline constexpr unsigned rdata_0089F24C = 0x0089F24Cu;
inline constexpr unsigned rdata_0089F254 = 0x0089F254u;
inline constexpr unsigned rdata_0089F258 = 0x0089F258u;
inline constexpr unsigned rdata_0089F25C = 0x0089F25Cu;
inline constexpr unsigned rdata_0089F260 = 0x0089F260u;
inline constexpr unsigned rdata_0089F264 = 0x0089F264u;
inline constexpr unsigned rdata_0089F274 = 0x0089F274u;
inline constexpr unsigned rdata_0089F298 = 0x0089F298u;
inline constexpr unsigned rdata_0089F3C0 = 0x0089F3C0u;
inline constexpr unsigned rdata_0089F3C4 = 0x0089F3C4u;
inline constexpr unsigned rdata_0089F71C = 0x0089F71Cu;
inline constexpr unsigned rdata_0089F730 = 0x0089F730u;
inline constexpr unsigned rdata_0089F744 = 0x0089F744u;
inline constexpr unsigned rdata_0089F75C = 0x0089F75Cu;
inline constexpr unsigned rdata_0089F774 = 0x0089F774u;
inline constexpr unsigned rdata_0089F794 = 0x0089F794u;
inline constexpr unsigned rdata_0089F7B4 = 0x0089F7B4u;
inline constexpr unsigned rdata_0089F7C4 = 0x0089F7C4u;
inline constexpr unsigned rdata_0089F7DC = 0x0089F7DCu;
inline constexpr unsigned rdata_0089F7EC = 0x0089F7ECu;
inline constexpr unsigned rdata_0089F814 = 0x0089F814u;
inline constexpr unsigned rdata_0089F828 = 0x0089F828u;
inline constexpr unsigned rdata_0089F83C = 0x0089F83Cu;
inline constexpr unsigned rdata_0089F84C = 0x0089F84Cu;
inline constexpr unsigned rdata_0089F85C = 0x0089F85Cu;
inline constexpr unsigned rdata_0089F86C = 0x0089F86Cu;
inline constexpr unsigned rdata_0089F87C = 0x0089F87Cu;
inline constexpr unsigned rdata_0089F89C = 0x0089F89Cu;
inline constexpr unsigned rdata_0089F8AC = 0x0089F8ACu;
inline constexpr unsigned rdata_0089F8D0 = 0x0089F8D0u;
inline constexpr unsigned rdata_0089F8EC = 0x0089F8ECu;
inline constexpr unsigned rdata_0089F904 = 0x0089F904u;
inline constexpr unsigned rdata_0089F914 = 0x0089F914u;
inline constexpr unsigned rdata_0089F928 = 0x0089F928u;
inline constexpr unsigned rdata_0089F934 = 0x0089F934u;
inline constexpr unsigned rdata_0089F948 = 0x0089F948u;
inline constexpr unsigned rdata_0089F954 = 0x0089F954u;
inline constexpr unsigned rdata_0089F960 = 0x0089F960u;
inline constexpr unsigned rdata_0089F974 = 0x0089F974u;
inline constexpr unsigned rdata_0089F980 = 0x0089F980u;
inline constexpr unsigned rdata_0089F99C = 0x0089F99Cu;
inline constexpr unsigned rdata_0089F9B0 = 0x0089F9B0u;
inline constexpr unsigned rdata_0089F9C8 = 0x0089F9C8u;
inline constexpr unsigned rdata_0089F9D8 = 0x0089F9D8u;
inline constexpr unsigned rdata_0089F9F4 = 0x0089F9F4u;
inline constexpr unsigned rdata_0089FA08 = 0x0089FA08u;
inline constexpr unsigned rdata_0089FA24 = 0x0089FA24u;
inline constexpr unsigned rdata_0089FA38 = 0x0089FA38u;
inline constexpr unsigned rdata_0089FA4C = 0x0089FA4Cu;
inline constexpr unsigned rdata_0089FA70 = 0x0089FA70u;
inline constexpr unsigned rdata_0089FA88 = 0x0089FA88u;
inline constexpr unsigned rdata_0089FAA8 = 0x0089FAA8u;
inline constexpr unsigned rdata_0089FAC0 = 0x0089FAC0u;
inline constexpr unsigned rdata_0089FAD4 = 0x0089FAD4u;
inline constexpr unsigned rdata_0089FAF0 = 0x0089FAF0u;
inline constexpr unsigned rdata_0089FAFC = 0x0089FAFCu;
inline constexpr unsigned rdata_0089FB14 = 0x0089FB14u;
inline constexpr unsigned rdata_0089FB28 = 0x0089FB28u;
inline constexpr unsigned rdata_0089FB44 = 0x0089FB44u;
inline constexpr unsigned rdata_0089FB5C = 0x0089FB5Cu;
inline constexpr unsigned rdata_0089FB74 = 0x0089FB74u;
inline constexpr unsigned rdata_0089FB90 = 0x0089FB90u;
inline constexpr unsigned rdata_0089FBAC = 0x0089FBACu;
inline constexpr unsigned rdata_0089FBDC = 0x0089FBDCu;
inline constexpr unsigned rdata_0089FBEC = 0x0089FBECu;
inline constexpr unsigned rdata_0089FC14 = 0x0089FC14u;
inline constexpr unsigned rdata_0089FC24 = 0x0089FC24u;
inline constexpr unsigned rdata_0089FC38 = 0x0089FC38u;
inline constexpr unsigned rdata_0089FC4C = 0x0089FC4Cu;
inline constexpr unsigned rdata_0089FC64 = 0x0089FC64u;
inline constexpr unsigned rdata_0089FC6C = 0x0089FC6Cu;
inline constexpr unsigned rdata_0089FC78 = 0x0089FC78u;
inline constexpr unsigned rdata_0089FC80 = 0x0089FC80u;
inline constexpr unsigned rdata_0089FC88 = 0x0089FC88u;
inline constexpr unsigned rdata_0089FC90 = 0x0089FC90u;
inline constexpr unsigned rdata_0089FC98 = 0x0089FC98u;
inline constexpr unsigned rdata_0089FCA0 = 0x0089FCA0u;
inline constexpr unsigned rdata_0089FCA8 = 0x0089FCA8u;
inline constexpr unsigned rdata_0089FCB0 = 0x0089FCB0u;
inline constexpr unsigned rdata_0089FCBC = 0x0089FCBCu;
inline constexpr unsigned rdata_0089FCC4 = 0x0089FCC4u;
inline constexpr unsigned rdata_0089FCCC = 0x0089FCCCu;
inline constexpr unsigned rdata_0089FCD4 = 0x0089FCD4u;
inline constexpr unsigned rdata_0089FCE0 = 0x0089FCE0u;
inline constexpr unsigned rdata_0089FCE8 = 0x0089FCE8u;
inline constexpr unsigned rdata_0089FCF0 = 0x0089FCF0u;
inline constexpr unsigned rdata_0089FCF8 = 0x0089FCF8u;
inline constexpr unsigned rdata_0089FD00 = 0x0089FD00u;
inline constexpr unsigned rdata_0089FD08 = 0x0089FD08u;
inline constexpr unsigned rdata_0089FD10 = 0x0089FD10u;
inline constexpr unsigned rdata_0089FD18 = 0x0089FD18u;
inline constexpr unsigned rdata_0089FD20 = 0x0089FD20u;
inline constexpr unsigned rdata_0089FD2C = 0x0089FD2Cu;
inline constexpr unsigned rdata_0089FD34 = 0x0089FD34u;
inline constexpr unsigned rdata_0089FD3C = 0x0089FD3Cu;
inline constexpr unsigned rdata_0089FD44 = 0x0089FD44u;
inline constexpr unsigned rdata_0089FD4C = 0x0089FD4Cu;
inline constexpr unsigned rdata_0089FD54 = 0x0089FD54u;
inline constexpr unsigned rdata_0089FD5C = 0x0089FD5Cu;
inline constexpr unsigned rdata_0089FD64 = 0x0089FD64u;
inline constexpr unsigned rdata_0089FD6C = 0x0089FD6Cu;
inline constexpr unsigned rdata_0089FD74 = 0x0089FD74u;
inline constexpr unsigned rdata_0089FD7C = 0x0089FD7Cu;
inline constexpr unsigned rdata_0089FD84 = 0x0089FD84u;
inline constexpr unsigned rdata_0089FD8C = 0x0089FD8Cu;
inline constexpr unsigned rdata_0089FD94 = 0x0089FD94u;
inline constexpr unsigned rdata_0089FD9C = 0x0089FD9Cu;
inline constexpr unsigned rdata_0089FDA4 = 0x0089FDA4u;
inline constexpr unsigned rdata_0089FDAC = 0x0089FDACu;
inline constexpr unsigned rdata_0089FDB4 = 0x0089FDB4u;
inline constexpr unsigned rdata_0089FDC0 = 0x0089FDC0u;
inline constexpr unsigned rdata_0089FDC8 = 0x0089FDC8u;
inline constexpr unsigned rdata_0089FDD0 = 0x0089FDD0u;
inline constexpr unsigned rdata_0089FDEC = 0x0089FDECu;
inline constexpr unsigned rdata_0089FE04 = 0x0089FE04u;
inline constexpr unsigned rdata_0089FE0C = 0x0089FE0Cu;
inline constexpr unsigned rdata_0089FE24 = 0x0089FE24u;
inline constexpr unsigned rdata_0089FE2C = 0x0089FE2Cu;
inline constexpr unsigned rdata_0089FE44 = 0x0089FE44u;
inline constexpr unsigned rdata_0089FE4C = 0x0089FE4Cu;
inline constexpr unsigned rdata_0089FE64 = 0x0089FE64u;
inline constexpr unsigned rdata_0089FE6C = 0x0089FE6Cu;
inline constexpr unsigned rdata_0089FE80 = 0x0089FE80u;
inline constexpr unsigned rdata_0089FE88 = 0x0089FE88u;
inline constexpr unsigned rdata_0089FEA0 = 0x0089FEA0u;
inline constexpr unsigned rdata_0089FEA8 = 0x0089FEA8u;
inline constexpr unsigned rdata_0089FEC0 = 0x0089FEC0u;
inline constexpr unsigned rdata_0089FEC8 = 0x0089FEC8u;
inline constexpr unsigned rdata_0089FEE0 = 0x0089FEE0u;
inline constexpr unsigned rdata_0089FEF8 = 0x0089FEF8u;
inline constexpr unsigned rdata_0089FF00 = 0x0089FF00u;
inline constexpr unsigned rdata_0089FF18 = 0x0089FF18u;
inline constexpr unsigned rdata_0089FF20 = 0x0089FF20u;
inline constexpr unsigned rdata_0089FF40 = 0x0089FF40u;
inline constexpr unsigned rdata_0089FF50 = 0x0089FF50u;
inline constexpr unsigned rdata_0089FF60 = 0x0089FF60u;
inline constexpr unsigned rdata_0089FF78 = 0x0089FF78u;
inline constexpr unsigned rdata_0089FF84 = 0x0089FF84u;
inline constexpr unsigned rdata_0089FF94 = 0x0089FF94u;
inline constexpr unsigned rdata_0089FFA8 = 0x0089FFA8u;
inline constexpr unsigned rdata_0089FFC0 = 0x0089FFC0u;
inline constexpr unsigned rdata_0089FFCC = 0x0089FFCCu;
inline constexpr unsigned rdata_0089FFE0 = 0x0089FFE0u;
inline constexpr unsigned rdata_0089FFF8 = 0x0089FFF8u;
inline constexpr unsigned rdata_008A000C = 0x008A000Cu;
inline constexpr unsigned rdata_008A0024 = 0x008A0024u;
inline constexpr unsigned rdata_008A0034 = 0x008A0034u;
inline constexpr unsigned rdata_008A0040 = 0x008A0040u;
inline constexpr unsigned rdata_008A004C = 0x008A004Cu;
inline constexpr unsigned rdata_008A005C = 0x008A005Cu;
inline constexpr unsigned rdata_008A0070 = 0x008A0070u;
inline constexpr unsigned rdata_008A007C = 0x008A007Cu;
inline constexpr unsigned rdata_008A0084 = 0x008A0084u;
inline constexpr unsigned rdata_008A0090 = 0x008A0090u;
inline constexpr unsigned rdata_008A00A8 = 0x008A00A8u;
inline constexpr unsigned rdata_008A00B8 = 0x008A00B8u;
inline constexpr unsigned rdata_008A00CC = 0x008A00CCu;
inline constexpr unsigned rdata_008A00DC = 0x008A00DCu;
inline constexpr unsigned rdata_008A00EC = 0x008A00ECu;
inline constexpr unsigned rdata_008A00F8 = 0x008A00F8u;
inline constexpr unsigned rdata_008A0104 = 0x008A0104u;
inline constexpr unsigned rdata_008A0114 = 0x008A0114u;
inline constexpr unsigned rdata_008A0128 = 0x008A0128u;
inline constexpr unsigned rdata_008A0138 = 0x008A0138u;
inline constexpr unsigned rdata_008A0148 = 0x008A0148u;
inline constexpr unsigned rdata_008A0158 = 0x008A0158u;
inline constexpr unsigned rdata_008A0174 = 0x008A0174u;
inline constexpr unsigned rdata_008A0188 = 0x008A0188u;
inline constexpr unsigned rdata_008A01A0 = 0x008A01A0u;
inline constexpr unsigned rdata_008A01B4 = 0x008A01B4u;
inline constexpr unsigned rdata_008A01C8 = 0x008A01C8u;
inline constexpr unsigned rdata_008A01D8 = 0x008A01D8u;
inline constexpr unsigned rdata_008A01E0 = 0x008A01E0u;
inline constexpr unsigned rdata_008A01EC = 0x008A01ECu;
inline constexpr unsigned rdata_008A0204 = 0x008A0204u;
inline constexpr unsigned rdata_008A0220 = 0x008A0220u;
inline constexpr unsigned rdata_008A0234 = 0x008A0234u;
inline constexpr unsigned rdata_008A0248 = 0x008A0248u;
inline constexpr unsigned rdata_008A025C = 0x008A025Cu;
inline constexpr unsigned rdata_008A026C = 0x008A026Cu;
inline constexpr unsigned rdata_008A0280 = 0x008A0280u;
inline constexpr unsigned rdata_008A029C = 0x008A029Cu;
inline constexpr unsigned rdata_008A02A0 = 0x008A02A0u;
inline constexpr unsigned rdata_008A0490 = 0x008A0490u;
inline constexpr unsigned rdata_008A04A4 = 0x008A04A4u;
inline constexpr unsigned rdata_008A04B8 = 0x008A04B8u;
inline constexpr unsigned rdata_008A04C4 = 0x008A04C4u;
inline constexpr unsigned rdata_008A04DC = 0x008A04DCu;
inline constexpr unsigned rdata_008A04EC = 0x008A04ECu;
inline constexpr unsigned rdata_008A0500 = 0x008A0500u;
inline constexpr unsigned rdata_008A050C = 0x008A050Cu;
inline constexpr unsigned rdata_008A0510 = 0x008A0510u;
inline constexpr unsigned rdata_008A0524 = 0x008A0524u;
inline constexpr unsigned rdata_008A0548 = 0x008A0548u;
inline constexpr unsigned rdata_008A0554 = 0x008A0554u;
inline constexpr unsigned rdata_008A0568 = 0x008A0568u;
inline constexpr unsigned rdata_008A0580 = 0x008A0580u;
inline constexpr unsigned rdata_008A0598 = 0x008A0598u;
inline constexpr unsigned rdata_008A05A8 = 0x008A05A8u;
inline constexpr unsigned rdata_008A05B8 = 0x008A05B8u;
inline constexpr unsigned rdata_008A05D0 = 0x008A05D0u;
inline constexpr unsigned rdata_008A05D8 = 0x008A05D8u;
inline constexpr unsigned rdata_008A05E0 = 0x008A05E0u;
inline constexpr unsigned rdata_008A05E8 = 0x008A05E8u;
inline constexpr unsigned rdata_008A05F4 = 0x008A05F4u;
inline constexpr unsigned rdata_008A0600 = 0x008A0600u;
inline constexpr unsigned rdata_008A060C = 0x008A060Cu;
inline constexpr unsigned rdata_008A0610 = 0x008A0610u;
inline constexpr unsigned rdata_008A061C = 0x008A061Cu;
inline constexpr unsigned rdata_008A0624 = 0x008A0624u;
inline constexpr unsigned rdata_008A062C = 0x008A062Cu;
inline constexpr unsigned rdata_008A0634 = 0x008A0634u;
inline constexpr unsigned rdata_008A063C = 0x008A063Cu;
inline constexpr unsigned rdata_008A0644 = 0x008A0644u;
inline constexpr unsigned rdata_008A064C = 0x008A064Cu;
inline constexpr unsigned rdata_008A0654 = 0x008A0654u;
inline constexpr unsigned rdata_008A065C = 0x008A065Cu;
inline constexpr unsigned rdata_008A0678 = 0x008A0678u;
inline constexpr unsigned rdata_008A06DC = 0x008A06DCu;
inline constexpr unsigned rdata_008A071C = 0x008A071Cu;
inline constexpr unsigned rdata_008A0758 = 0x008A0758u;
inline constexpr unsigned rdata_008A0770 = 0x008A0770u;
inline constexpr unsigned rdata_008A0788 = 0x008A0788u;
inline constexpr unsigned rdata_008A0B8C = 0x008A0B8Cu;
inline constexpr unsigned rdata_008A0BAC = 0x008A0BACu;
inline constexpr unsigned rdata_008A0BB8 = 0x008A0BB8u;
inline constexpr unsigned rdata_008A0BBC = 0x008A0BBCu;
inline constexpr unsigned rdata_008A0BCC = 0x008A0BCCu;
inline constexpr unsigned rdata_008A0BD8 = 0x008A0BD8u;
inline constexpr unsigned rdata_008A0BE8 = 0x008A0BE8u;
inline constexpr unsigned rdata_008A0BF8 = 0x008A0BF8u;
inline constexpr unsigned rdata_008A0C04 = 0x008A0C04u;
inline constexpr unsigned rdata_008A0C10 = 0x008A0C10u;
inline constexpr unsigned rdata_008A0C18 = 0x008A0C18u;
inline constexpr unsigned rdata_008A0C24 = 0x008A0C24u;
inline constexpr unsigned rdata_008A0C2C = 0x008A0C2Cu;
inline constexpr unsigned rdata_008A0C38 = 0x008A0C38u;
inline constexpr unsigned rdata_008A0C40 = 0x008A0C40u;
inline constexpr unsigned rdata_008A0C48 = 0x008A0C48u;
inline constexpr unsigned rdata_008A0C50 = 0x008A0C50u;
inline constexpr unsigned rdata_008A0C58 = 0x008A0C58u;
inline constexpr unsigned rdata_008A0C60 = 0x008A0C60u;
inline constexpr unsigned rdata_008A0C68 = 0x008A0C68u;
inline constexpr unsigned rdata_008A0C84 = 0x008A0C84u;
inline constexpr unsigned rdata_008A0C90 = 0x008A0C90u;
inline constexpr unsigned rdata_008A0CA4 = 0x008A0CA4u;
inline constexpr unsigned rdata_008A0CB0 = 0x008A0CB0u;
inline constexpr unsigned rdata_008A0CC0 = 0x008A0CC0u;
inline constexpr unsigned rdata_008A0CC8 = 0x008A0CC8u;
inline constexpr unsigned rdata_008A0CD0 = 0x008A0CD0u;
inline constexpr unsigned rdata_008A0CDC = 0x008A0CDCu;
inline constexpr unsigned rdata_008A0CE4 = 0x008A0CE4u;
inline constexpr unsigned rdata_008A0CF0 = 0x008A0CF0u;
inline constexpr unsigned rdata_008A0CF8 = 0x008A0CF8u;
inline constexpr unsigned rdata_008A0D00 = 0x008A0D00u;
inline constexpr unsigned rdata_008A0D48 = 0x008A0D48u;
inline constexpr unsigned rdata_008A0D54 = 0x008A0D54u;
inline constexpr unsigned rdata_008A0D5C = 0x008A0D5Cu;
inline constexpr unsigned rdata_008A0D74 = 0x008A0D74u;
inline constexpr unsigned rdata_008A0D80 = 0x008A0D80u;
inline constexpr unsigned rdata_008A0D88 = 0x008A0D88u;
inline constexpr unsigned rdata_008A0D90 = 0x008A0D90u;
inline constexpr unsigned rdata_008A0D98 = 0x008A0D98u;
inline constexpr unsigned rdata_008A0DB4 = 0x008A0DB4u;
inline constexpr unsigned rdata_008A0DD4 = 0x008A0DD4u;
inline constexpr unsigned rdata_008A0DE0 = 0x008A0DE0u;
inline constexpr unsigned rdata_008A0DEC = 0x008A0DECu;
inline constexpr unsigned rdata_008A0E00 = 0x008A0E00u;
inline constexpr unsigned rdata_008A0ECC = 0x008A0ECCu;
inline constexpr unsigned rdata_008A0EFC = 0x008A0EFCu;
inline constexpr unsigned rdata_008A0F18 = 0x008A0F18u;
inline constexpr unsigned rdata_008A0F24 = 0x008A0F24u;
inline constexpr unsigned rdata_008A0F30 = 0x008A0F30u;
inline constexpr unsigned rdata_008A0F4C = 0x008A0F4Cu;
inline constexpr unsigned rdata_008A0F64 = 0x008A0F64u;
inline constexpr unsigned rdata_008A0F7C = 0x008A0F7Cu;
inline constexpr unsigned rdata_008A0F88 = 0x008A0F88u;
inline constexpr unsigned rdata_008A0F90 = 0x008A0F90u;
inline constexpr unsigned rdata_008A0F98 = 0x008A0F98u;
inline constexpr unsigned rdata_008A0FB0 = 0x008A0FB0u;
inline constexpr unsigned rdata_008A0FBC = 0x008A0FBCu;
inline constexpr unsigned rdata_008A0FEC = 0x008A0FECu;
inline constexpr unsigned rdata_008A0FF8 = 0x008A0FF8u;
inline constexpr unsigned rdata_008A1008 = 0x008A1008u;
inline constexpr unsigned rdata_008A1014 = 0x008A1014u;
inline constexpr unsigned rdata_008A1020 = 0x008A1020u;
inline constexpr unsigned rdata_008A102C = 0x008A102Cu;
inline constexpr unsigned rdata_008A1034 = 0x008A1034u;
inline constexpr unsigned rdata_008A1058 = 0x008A1058u;
inline constexpr unsigned rdata_008A1068 = 0x008A1068u;
inline constexpr unsigned rdata_008A108C = 0x008A108Cu;
inline constexpr unsigned rdata_008A10A8 = 0x008A10A8u;
inline constexpr unsigned rdata_008A10CC = 0x008A10CCu;
inline constexpr unsigned rdata_008A10F4 = 0x008A10F4u;
inline constexpr unsigned rdata_008A111C = 0x008A111Cu;
inline constexpr unsigned rdata_008A1148 = 0x008A1148u;
inline constexpr unsigned rdata_008A1154 = 0x008A1154u;
inline constexpr unsigned rdata_008A1160 = 0x008A1160u;
inline constexpr unsigned rdata_008A1168 = 0x008A1168u;
inline constexpr unsigned rdata_008A1174 = 0x008A1174u;
inline constexpr unsigned rdata_008A1180 = 0x008A1180u;
inline constexpr unsigned rdata_008A118C = 0x008A118Cu;
inline constexpr unsigned rdata_008A1198 = 0x008A1198u;
inline constexpr unsigned rdata_008A11A0 = 0x008A11A0u;
inline constexpr unsigned rdata_008A11A8 = 0x008A11A8u;
inline constexpr unsigned rdata_008A11B0 = 0x008A11B0u;
inline constexpr unsigned rdata_008A11BC = 0x008A11BCu;
inline constexpr unsigned rdata_008A11C4 = 0x008A11C4u;
inline constexpr unsigned rdata_008A11CC = 0x008A11CCu;
inline constexpr unsigned rdata_008A11D8 = 0x008A11D8u;
inline constexpr unsigned rdata_008A11E0 = 0x008A11E0u;
inline constexpr unsigned rdata_008A11EC = 0x008A11ECu;
inline constexpr unsigned rdata_008A11F4 = 0x008A11F4u;
inline constexpr unsigned rdata_008A11FC = 0x008A11FCu;
inline constexpr unsigned rdata_008A120C = 0x008A120Cu;
inline constexpr unsigned rdata_008A1214 = 0x008A1214u;
inline constexpr unsigned rdata_008A121C = 0x008A121Cu;
inline constexpr unsigned rdata_008A1224 = 0x008A1224u;
inline constexpr unsigned rdata_008A122C = 0x008A122Cu;
inline constexpr unsigned rdata_008A1238 = 0x008A1238u;
inline constexpr unsigned rdata_008A1244 = 0x008A1244u;
inline constexpr unsigned rdata_008A1258 = 0x008A1258u;
inline constexpr unsigned rdata_008A126C = 0x008A126Cu;
inline constexpr unsigned rdata_008A1274 = 0x008A1274u;
inline constexpr unsigned rdata_008A1280 = 0x008A1280u;
inline constexpr unsigned rdata_008A128C = 0x008A128Cu;
inline constexpr unsigned rdata_008A1294 = 0x008A1294u;
inline constexpr unsigned rdata_008A12B0 = 0x008A12B0u;
inline constexpr unsigned rdata_008A12BC = 0x008A12BCu;
inline constexpr unsigned rdata_008A12D0 = 0x008A12D0u;
inline constexpr unsigned rdata_008A12E8 = 0x008A12E8u;
inline constexpr unsigned rdata_008A12F8 = 0x008A12F8u;
inline constexpr unsigned rdata_008A1304 = 0x008A1304u;
inline constexpr unsigned rdata_008A1314 = 0x008A1314u;
inline constexpr unsigned rdata_008A1320 = 0x008A1320u;
inline constexpr unsigned rdata_008A1348 = 0x008A1348u;
inline constexpr unsigned rdata_008A1358 = 0x008A1358u;
inline constexpr unsigned rdata_008A136C = 0x008A136Cu;
inline constexpr unsigned rdata_008A1374 = 0x008A1374u;
inline constexpr unsigned rdata_008A1388 = 0x008A1388u;
inline constexpr unsigned rdata_008A139C = 0x008A139Cu;
inline constexpr unsigned rdata_008A1448 = 0x008A1448u;
inline constexpr unsigned rdata_008A1490 = 0x008A1490u;
inline constexpr unsigned rdata_008A159C = 0x008A159Cu;
inline constexpr unsigned rdata_008A15A8 = 0x008A15A8u;
inline constexpr unsigned rdata_008A15B4 = 0x008A15B4u;
inline constexpr unsigned rdata_008A15C0 = 0x008A15C0u;
inline constexpr unsigned rdata_008A15C8 = 0x008A15C8u;
inline constexpr unsigned rdata_008A15D0 = 0x008A15D0u;
inline constexpr unsigned rdata_008A15D4 = 0x008A15D4u;
inline constexpr unsigned rdata_008A15F4 = 0x008A15F4u;
inline constexpr unsigned rdata_008A160C = 0x008A160Cu;
inline constexpr unsigned rdata_008A161C = 0x008A161Cu;
inline constexpr unsigned rdata_008A1630 = 0x008A1630u;
inline constexpr unsigned rdata_008A163C = 0x008A163Cu;
inline constexpr unsigned rdata_008A164C = 0x008A164Cu;
inline constexpr unsigned rdata_008A1658 = 0x008A1658u;
inline constexpr unsigned rdata_008A1664 = 0x008A1664u;
inline constexpr unsigned rdata_008A1680 = 0x008A1680u;
inline constexpr unsigned rdata_008A1690 = 0x008A1690u;
inline constexpr unsigned rdata_008A16A4 = 0x008A16A4u;
inline constexpr unsigned rdata_008A16B0 = 0x008A16B0u;
inline constexpr unsigned rdata_008A16C4 = 0x008A16C4u;
inline constexpr unsigned rdata_008A16D0 = 0x008A16D0u;
inline constexpr unsigned rdata_008A173C = 0x008A173Cu;
inline constexpr unsigned rdata_008A1744 = 0x008A1744u;
inline constexpr unsigned rdata_008A1750 = 0x008A1750u;
inline constexpr unsigned rdata_008A1764 = 0x008A1764u;
inline constexpr unsigned rdata_008A179C = 0x008A179Cu;
inline constexpr unsigned rdata_008A17D0 = 0x008A17D0u;
inline constexpr unsigned rdata_008A17E0 = 0x008A17E0u;
inline constexpr unsigned rdata_008A1810 = 0x008A1810u;
inline constexpr unsigned rdata_008A182C = 0x008A182Cu;
inline constexpr unsigned rdata_008A183C = 0x008A183Cu;
inline constexpr unsigned rdata_008A1850 = 0x008A1850u;
inline constexpr unsigned rdata_008A1864 = 0x008A1864u;
inline constexpr unsigned rdata_008A1878 = 0x008A1878u;
inline constexpr unsigned rdata_008A18F0 = 0x008A18F0u;
inline constexpr unsigned rdata_008A18F8 = 0x008A18F8u;
inline constexpr unsigned rdata_008A1908 = 0x008A1908u;
inline constexpr unsigned rdata_008A1914 = 0x008A1914u;
inline constexpr unsigned rdata_008A1924 = 0x008A1924u;
inline constexpr unsigned rdata_008A1934 = 0x008A1934u;
inline constexpr unsigned rdata_008A1944 = 0x008A1944u;
inline constexpr unsigned rdata_008A1964 = 0x008A1964u;
inline constexpr unsigned rdata_008A1970 = 0x008A1970u;
inline constexpr unsigned rdata_008A1B68 = 0x008A1B68u;
inline constexpr unsigned rdata_008A1B70 = 0x008A1B70u;
inline constexpr unsigned rdata_008A1BAC = 0x008A1BACu;
inline constexpr unsigned rdata_008A1BC0 = 0x008A1BC0u;
inline constexpr unsigned rdata_008A1BD0 = 0x008A1BD0u;
inline constexpr unsigned rdata_008A1BE0 = 0x008A1BE0u;
inline constexpr unsigned rdata_008A1BEC = 0x008A1BECu;
inline constexpr unsigned rdata_008A1BF4 = 0x008A1BF4u;
inline constexpr unsigned rdata_008A1C00 = 0x008A1C00u;
inline constexpr unsigned rdata_008A1C0C = 0x008A1C0Cu;
inline constexpr unsigned rdata_008A1C20 = 0x008A1C20u;
inline constexpr unsigned rdata_008A1C34 = 0x008A1C34u;
inline constexpr unsigned rdata_008A1C48 = 0x008A1C48u;
inline constexpr unsigned rdata_008A1C84 = 0x008A1C84u;
inline constexpr unsigned rdata_008A1C94 = 0x008A1C94u;
inline constexpr unsigned rdata_008A1CDC = 0x008A1CDCu;
inline constexpr unsigned rdata_008A1D2C = 0x008A1D2Cu;
inline constexpr unsigned rdata_008A1D40 = 0x008A1D40u;
inline constexpr unsigned rdata_008A1D58 = 0x008A1D58u;
inline constexpr unsigned rdata_008A1DA8 = 0x008A1DA8u;
inline constexpr unsigned rdata_008A1DC8 = 0x008A1DC8u;
inline constexpr unsigned rdata_008A1E10 = 0x008A1E10u;
inline constexpr unsigned rdata_008A1E54 = 0x008A1E54u;
inline constexpr unsigned rdata_008A1E64 = 0x008A1E64u;
inline constexpr unsigned rdata_008A1E6C = 0x008A1E6Cu;
inline constexpr unsigned rdata_008A1EB8 = 0x008A1EB8u;
inline constexpr unsigned rdata_008A1EC8 = 0x008A1EC8u;
inline constexpr unsigned rdata_008A1EE0 = 0x008A1EE0u;
inline constexpr unsigned rdata_008A1EF0 = 0x008A1EF0u;
inline constexpr unsigned rdata_008A1F08 = 0x008A1F08u;
inline constexpr unsigned rdata_008A1F14 = 0x008A1F14u;
inline constexpr unsigned rdata_008A1F2C = 0x008A1F2Cu;
inline constexpr unsigned rdata_008A1F88 = 0x008A1F88u;
inline constexpr unsigned rdata_008A1F9C = 0x008A1F9Cu;
inline constexpr unsigned rdata_008A1FB8 = 0x008A1FB8u;
inline constexpr unsigned rdata_008A1FD0 = 0x008A1FD0u;
inline constexpr unsigned rdata_008A1FE0 = 0x008A1FE0u;
inline constexpr unsigned rdata_008A1FF4 = 0x008A1FF4u;
inline constexpr unsigned rdata_008A2008 = 0x008A2008u;
inline constexpr unsigned rdata_008A201C = 0x008A201Cu;
inline constexpr unsigned rdata_008A2034 = 0x008A2034u;
inline constexpr unsigned rdata_008A2048 = 0x008A2048u;
inline constexpr unsigned rdata_008A2058 = 0x008A2058u;
inline constexpr unsigned rdata_008A2060 = 0x008A2060u;
inline constexpr unsigned rdata_008A2070 = 0x008A2070u;
inline constexpr unsigned rdata_008A20CC = 0x008A20CCu;
inline constexpr unsigned rdata_008A20EC = 0x008A20ECu;
inline constexpr unsigned rdata_008A210C = 0x008A210Cu;
inline constexpr unsigned rdata_008A211C = 0x008A211Cu;
inline constexpr unsigned rdata_008A2138 = 0x008A2138u;
inline constexpr unsigned rdata_008A2148 = 0x008A2148u;
inline constexpr unsigned rdata_008A2160 = 0x008A2160u;
inline constexpr unsigned rdata_008A2170 = 0x008A2170u;
inline constexpr unsigned rdata_008A2188 = 0x008A2188u;
inline constexpr unsigned rdata_008A219C = 0x008A219Cu;
inline constexpr unsigned rdata_008A21AC = 0x008A21ACu;
inline constexpr unsigned rdata_008A21BC = 0x008A21BCu;
inline constexpr unsigned rdata_008A21CC = 0x008A21CCu;
inline constexpr unsigned rdata_008A21DC = 0x008A21DCu;
inline constexpr unsigned rdata_008A21F0 = 0x008A21F0u;
inline constexpr unsigned rdata_008A2200 = 0x008A2200u;
inline constexpr unsigned rdata_008A2210 = 0x008A2210u;
inline constexpr unsigned rdata_008A221C = 0x008A221Cu;
inline constexpr unsigned rdata_008A2228 = 0x008A2228u;
inline constexpr unsigned rdata_008A2238 = 0x008A2238u;
inline constexpr unsigned rdata_008A2248 = 0x008A2248u;
inline constexpr unsigned rdata_008A2268 = 0x008A2268u;
inline constexpr unsigned rdata_008A2278 = 0x008A2278u;
inline constexpr unsigned rdata_008A2288 = 0x008A2288u;
inline constexpr unsigned rdata_008A229C = 0x008A229Cu;
inline constexpr unsigned rdata_008A22AC = 0x008A22ACu;
inline constexpr unsigned rdata_008A22BC = 0x008A22BCu;
inline constexpr unsigned rdata_008A22CC = 0x008A22CCu;
inline constexpr unsigned rdata_008A22FC = 0x008A22FCu;
inline constexpr unsigned rdata_008A2314 = 0x008A2314u;
inline constexpr unsigned rdata_008A2324 = 0x008A2324u;
inline constexpr unsigned rdata_008A2330 = 0x008A2330u;
inline constexpr unsigned rdata_008A2340 = 0x008A2340u;
inline constexpr unsigned rdata_008A234C = 0x008A234Cu;
inline constexpr unsigned rdata_008A2384 = 0x008A2384u;
inline constexpr unsigned rdata_008A2398 = 0x008A2398u;
inline constexpr unsigned rdata_008A23B4 = 0x008A23B4u;
inline constexpr unsigned rdata_008A23C8 = 0x008A23C8u;
inline constexpr unsigned rdata_008A23E0 = 0x008A23E0u;
inline constexpr unsigned rdata_008A23F8 = 0x008A23F8u;
inline constexpr unsigned rdata_008A24A0 = 0x008A24A0u;
inline constexpr unsigned rdata_008A24AC = 0x008A24ACu;
inline constexpr unsigned rdata_008A24C0 = 0x008A24C0u;
inline constexpr unsigned rdata_008A24D0 = 0x008A24D0u;
inline constexpr unsigned rdata_008A24DC = 0x008A24DCu;
inline constexpr unsigned rdata_008A24E8 = 0x008A24E8u;
inline constexpr unsigned rdata_008A24F8 = 0x008A24F8u;
inline constexpr unsigned rdata_008A252C = 0x008A252Cu;
inline constexpr unsigned rdata_008A2538 = 0x008A2538u;
inline constexpr unsigned rdata_008A2568 = 0x008A2568u;
inline constexpr unsigned rdata_008A257C = 0x008A257Cu;
inline constexpr unsigned rdata_008A258C = 0x008A258Cu;
inline constexpr unsigned rdata_008A2598 = 0x008A2598u;
inline constexpr unsigned rdata_008A25B8 = 0x008A25B8u;
inline constexpr unsigned rdata_008A25D0 = 0x008A25D0u;
inline constexpr unsigned rdata_008A25DC = 0x008A25DCu;
inline constexpr unsigned rdata_008A25E0 = 0x008A25E0u;
inline constexpr unsigned rdata_008A25F0 = 0x008A25F0u;
inline constexpr unsigned rdata_008A2604 = 0x008A2604u;
inline constexpr unsigned rdata_008A2624 = 0x008A2624u;
inline constexpr unsigned rdata_008A2630 = 0x008A2630u;
inline constexpr unsigned rdata_008A2648 = 0x008A2648u;
inline constexpr unsigned rdata_008A265C = 0x008A265Cu;
inline constexpr unsigned rdata_008A2674 = 0x008A2674u;
inline constexpr unsigned rdata_008A2684 = 0x008A2684u;
inline constexpr unsigned rdata_008A2694 = 0x008A2694u;
inline constexpr unsigned rdata_008A26BC = 0x008A26BCu;
inline constexpr unsigned rdata_008A26E8 = 0x008A26E8u;
inline constexpr unsigned rdata_008A26F8 = 0x008A26F8u;
inline constexpr unsigned rdata_008A2704 = 0x008A2704u;
inline constexpr unsigned rdata_008A2718 = 0x008A2718u;
inline constexpr unsigned rdata_008A2728 = 0x008A2728u;
inline constexpr unsigned rdata_008A2734 = 0x008A2734u;
inline constexpr unsigned rdata_008A2744 = 0x008A2744u;
inline constexpr unsigned rdata_008A27A0 = 0x008A27A0u;
inline constexpr unsigned rdata_008A27A8 = 0x008A27A8u;
inline constexpr unsigned rdata_008A27BC = 0x008A27BCu;
inline constexpr unsigned rdata_008A29B0 = 0x008A29B0u;
inline constexpr unsigned rdata_008A29C0 = 0x008A29C0u;
inline constexpr unsigned rdata_008A29D8 = 0x008A29D8u;
inline constexpr unsigned rdata_008A29E4 = 0x008A29E4u;
inline constexpr unsigned rdata_008A29F4 = 0x008A29F4u;
inline constexpr unsigned rdata_008A2A04 = 0x008A2A04u;
inline constexpr unsigned rdata_008A2A14 = 0x008A2A14u;
inline constexpr unsigned rdata_008A2A24 = 0x008A2A24u;
inline constexpr unsigned rdata_008A2A30 = 0x008A2A30u;
inline constexpr unsigned rdata_008A2A40 = 0x008A2A40u;
inline constexpr unsigned rdata_008A2A74 = 0x008A2A74u;
inline constexpr unsigned rdata_008A2A84 = 0x008A2A84u;
inline constexpr unsigned rdata_008A2A8C = 0x008A2A8Cu;
inline constexpr unsigned rdata_008A2A94 = 0x008A2A94u;
inline constexpr unsigned rdata_008A2B28 = 0x008A2B28u;
inline constexpr unsigned rdata_008A2B30 = 0x008A2B30u;
inline constexpr unsigned rdata_008A2B38 = 0x008A2B38u;
inline constexpr unsigned rdata_008A2B40 = 0x008A2B40u;
inline constexpr unsigned rdata_008A2B48 = 0x008A2B48u;
inline constexpr unsigned rdata_008A2B58 = 0x008A2B58u;
inline constexpr unsigned rdata_008A2B64 = 0x008A2B64u;
inline constexpr unsigned rdata_008A2B74 = 0x008A2B74u;
inline constexpr unsigned rdata_008A2B80 = 0x008A2B80u;
inline constexpr unsigned rdata_008A2BA0 = 0x008A2BA0u;
inline constexpr unsigned rdata_008A2BE8 = 0x008A2BE8u;
inline constexpr unsigned rdata_008A2C14 = 0x008A2C14u;
inline constexpr unsigned rdata_008A2C68 = 0x008A2C68u;
inline constexpr unsigned rdata_008A2C94 = 0x008A2C94u;
inline constexpr unsigned rdata_008A2CA4 = 0x008A2CA4u;
inline constexpr unsigned rdata_008A2D00 = 0x008A2D00u;
inline constexpr unsigned rdata_008A2D0C = 0x008A2D0Cu;
inline constexpr unsigned rdata_008A2D18 = 0x008A2D18u;
inline constexpr unsigned rdata_008A2D4C = 0x008A2D4Cu;
inline constexpr unsigned rdata_008A2D54 = 0x008A2D54u;
inline constexpr unsigned rdata_008A2D58 = 0x008A2D58u;
inline constexpr unsigned rdata_008A2D5C = 0x008A2D5Cu;
inline constexpr unsigned rdata_008A2D68 = 0x008A2D68u;
inline constexpr unsigned rdata_008A2D74 = 0x008A2D74u;
inline constexpr unsigned rdata_008A2D80 = 0x008A2D80u;
inline constexpr unsigned rdata_008A2D8C = 0x008A2D8Cu;
inline constexpr unsigned rdata_008A2D98 = 0x008A2D98u;
inline constexpr unsigned rdata_008A2DA4 = 0x008A2DA4u;
inline constexpr unsigned rdata_008A2DB8 = 0x008A2DB8u;
inline constexpr unsigned rdata_008A2DCC = 0x008A2DCCu;
inline constexpr unsigned rdata_008A2DE0 = 0x008A2DE0u;
inline constexpr unsigned rdata_008A2DEC = 0x008A2DECu;
inline constexpr unsigned rdata_008A2E54 = 0x008A2E54u;
inline constexpr unsigned rdata_008A2E5C = 0x008A2E5Cu;
inline constexpr unsigned rdata_008A2E68 = 0x008A2E68u;
inline constexpr unsigned rdata_008A2E70 = 0x008A2E70u;
inline constexpr unsigned rdata_008A2E78 = 0x008A2E78u;
inline constexpr unsigned rdata_008A2E84 = 0x008A2E84u;
inline constexpr unsigned rdata_008A2E90 = 0x008A2E90u;
inline constexpr unsigned rdata_008A2EA0 = 0x008A2EA0u;
inline constexpr unsigned rdata_008A2EB8 = 0x008A2EB8u;
inline constexpr unsigned rdata_008A2ECC = 0x008A2ECCu;
inline constexpr unsigned rdata_008A2ED8 = 0x008A2ED8u;
inline constexpr unsigned rdata_008A2EE0 = 0x008A2EE0u;
inline constexpr unsigned rdata_008A2EE8 = 0x008A2EE8u;
inline constexpr unsigned rdata_008A2EF8 = 0x008A2EF8u;
inline constexpr unsigned rdata_008A2F00 = 0x008A2F00u;
inline constexpr unsigned rdata_008A2F08 = 0x008A2F08u;
inline constexpr unsigned rdata_008A2F14 = 0x008A2F14u;
inline constexpr unsigned rdata_008A2F24 = 0x008A2F24u;
inline constexpr unsigned rdata_008A2F30 = 0x008A2F30u;
inline constexpr unsigned rdata_008A2F44 = 0x008A2F44u;
inline constexpr unsigned rdata_008A2F50 = 0x008A2F50u;
inline constexpr unsigned rdata_008A2F58 = 0x008A2F58u;
inline constexpr unsigned rdata_008A2F64 = 0x008A2F64u;
inline constexpr unsigned rdata_008A2F70 = 0x008A2F70u;
inline constexpr unsigned rdata_008A2F78 = 0x008A2F78u;
inline constexpr unsigned rdata_008A2F84 = 0x008A2F84u;
inline constexpr unsigned rdata_008A6C3C = 0x008A6C3Cu;
inline constexpr unsigned rdata_008A7258 = 0x008A7258u;
inline constexpr unsigned rdata_008A7ACC = 0x008A7ACCu;
inline constexpr unsigned rdata_008A7AE4 = 0x008A7AE4u;
inline constexpr unsigned rdata_008A8608 = 0x008A8608u;
inline constexpr unsigned rdata_008A8624 = 0x008A8624u;
inline constexpr unsigned rdata_008A863C = 0x008A863Cu;
inline constexpr unsigned rdata_008A8654 = 0x008A8654u;
inline constexpr unsigned rdata_008A866C = 0x008A866Cu;
inline constexpr unsigned rdata_008A8D30 = 0x008A8D30u;
inline constexpr unsigned rdata_008A8D4C = 0x008A8D4Cu;
inline constexpr unsigned rdata_008A8DD0 = 0x008A8DD0u;
inline constexpr unsigned rdata_008A92A8 = 0x008A92A8u;
inline constexpr unsigned rdata_008ADF48 = 0x008ADF48u;
inline constexpr unsigned rdata_008AEBAC = 0x008AEBACu;
inline constexpr unsigned rdata_008AF5D8 = 0x008AF5D8u;
inline constexpr unsigned rdata_008AF5EC = 0x008AF5ECu;
inline constexpr unsigned rdata_008AF5F8 = 0x008AF5F8u;
inline constexpr unsigned rdata_008AF604 = 0x008AF604u;
inline constexpr unsigned rdata_008AF610 = 0x008AF610u;
inline constexpr unsigned rdata_008AF61C = 0x008AF61Cu;
inline constexpr unsigned rdata_008AF628 = 0x008AF628u;
inline constexpr unsigned rdata_008AF6A0 = 0x008AF6A0u;
inline constexpr unsigned rdata_008AF6A8 = 0x008AF6A8u;
inline constexpr unsigned rdata_008AF6DC = 0x008AF6DCu;
inline constexpr unsigned rdata_008AF710 = 0x008AF710u;
inline constexpr unsigned rdata_008AF744 = 0x008AF744u;
inline constexpr unsigned rdata_008AF77C = 0x008AF77Cu;
inline constexpr unsigned rdata_008AF7B0 = 0x008AF7B0u;
inline constexpr unsigned rdata_008AF7E4 = 0x008AF7E4u;
inline constexpr unsigned rdata_008AF818 = 0x008AF818u;
inline constexpr unsigned rdata_008AF84C = 0x008AF84Cu;
inline constexpr unsigned rdata_008AF880 = 0x008AF880u;
inline constexpr unsigned rdata_008AF8B4 = 0x008AF8B4u;
inline constexpr unsigned rdata_008AF8E8 = 0x008AF8E8u;
inline constexpr unsigned rdata_008AF91C = 0x008AF91Cu;
inline constexpr unsigned rdata_008AF950 = 0x008AF950u;
inline constexpr unsigned rdata_008AFEC0 = 0x008AFEC0u;
inline constexpr unsigned rdata_008B4C4C = 0x008B4C4Cu;
inline constexpr unsigned rdata_008B4C58 = 0x008B4C58u;
inline constexpr unsigned rdata_008B5120 = 0x008B5120u;
inline constexpr unsigned rdata_008B5134 = 0x008B5134u;
inline constexpr unsigned rdata_008B5148 = 0x008B5148u;
inline constexpr unsigned rdata_008B515C = 0x008B515Cu;
inline constexpr unsigned rdata_008B5164 = 0x008B5164u;
inline constexpr unsigned rdata_008B516C = 0x008B516Cu;
inline constexpr unsigned rdata_008B6948 = 0x008B6948u;
inline constexpr unsigned rdata_008B6958 = 0x008B6958u;
inline constexpr unsigned rdata_008B6968 = 0x008B6968u;
inline constexpr unsigned rdata_008B6978 = 0x008B6978u;
inline constexpr unsigned rdata_008B6988 = 0x008B6988u;
inline constexpr unsigned rdata_008B6990 = 0x008B6990u;
inline constexpr unsigned rdata_008B69A4 = 0x008B69A4u;
inline constexpr unsigned rdata_008B69D4 = 0x008B69D4u;
inline constexpr unsigned rdata_008B6EC0 = 0x008B6EC0u;
inline constexpr unsigned rdata_008B71E8 = 0x008B71E8u;
inline constexpr unsigned rdata_008B71F7 = 0x008B71F7u;
inline constexpr unsigned rdata_008B7200 = 0x008B7200u;
inline constexpr unsigned rdata_008B7210 = 0x008B7210u;
inline constexpr unsigned rdata_008B7218 = 0x008B7218u;
inline constexpr unsigned rdata_008B722C = 0x008B722Cu;
inline constexpr unsigned rdata_008B7240 = 0x008B7240u;
inline constexpr unsigned rdata_008B724C = 0x008B724Cu;
inline constexpr unsigned rdata_008B7258 = 0x008B7258u;
inline constexpr unsigned rdata_008B7260 = 0x008B7260u;
inline constexpr unsigned rdata_008B726C = 0x008B726Cu;
inline constexpr unsigned rdata_008B7274 = 0x008B7274u;
inline constexpr unsigned rdata_008B727C = 0x008B727Cu;
inline constexpr unsigned rdata_008B7284 = 0x008B7284u;
inline constexpr unsigned rdata_008B728C = 0x008B728Cu;
inline constexpr unsigned rdata_008B7294 = 0x008B7294u;
inline constexpr unsigned rdata_008B729C = 0x008B729Cu;
inline constexpr unsigned rdata_008B72A4 = 0x008B72A4u;
inline constexpr unsigned rdata_008B72AC = 0x008B72ACu;
inline constexpr unsigned rdata_008B72B8 = 0x008B72B8u;
inline constexpr unsigned rdata_008B72D8 = 0x008B72D8u;
inline constexpr unsigned rdata_008B72EC = 0x008B72ECu;
inline constexpr unsigned rdata_008B72F4 = 0x008B72F4u;
inline constexpr unsigned rdata_008B72FC = 0x008B72FCu;
inline constexpr unsigned rdata_008B7304 = 0x008B7304u;
inline constexpr unsigned rdata_008B730C = 0x008B730Cu;
inline constexpr unsigned rdata_008B7314 = 0x008B7314u;
inline constexpr unsigned rdata_008B7328 = 0x008B7328u;
inline constexpr unsigned rdata_008B7334 = 0x008B7334u;
inline constexpr unsigned rdata_008B7348 = 0x008B7348u;
inline constexpr unsigned rdata_008B7358 = 0x008B7358u;
inline constexpr unsigned rdata_008B7368 = 0x008B7368u;
inline constexpr unsigned rdata_008B737C = 0x008B737Cu;
inline constexpr unsigned rdata_008B7390 = 0x008B7390u;
inline constexpr unsigned rdata_008B73A8 = 0x008B73A8u;
inline constexpr unsigned rdata_008B73B8 = 0x008B73B8u;
inline constexpr unsigned rdata_008B73C8 = 0x008B73C8u;
inline constexpr unsigned rdata_008B73E0 = 0x008B73E0u;
inline constexpr unsigned rdata_008B73F8 = 0x008B73F8u;
inline constexpr unsigned rdata_008B7410 = 0x008B7410u;
inline constexpr unsigned rdata_008B7424 = 0x008B7424u;
inline constexpr unsigned rdata_008B7434 = 0x008B7434u;
inline constexpr unsigned rdata_008B74E4 = 0x008B74E4u;
inline constexpr unsigned rdata_008B7500 = 0x008B7500u;
inline constexpr unsigned rdata_008B750C = 0x008B750Cu;
inline constexpr unsigned rdata_008B7518 = 0x008B7518u;
inline constexpr unsigned rdata_008B75A4 = 0x008B75A4u;
inline constexpr unsigned rdata_008B75C4 = 0x008B75C4u;
inline constexpr unsigned rdata_008B75E0 = 0x008B75E0u;
inline constexpr unsigned rdata_008B7658 = 0x008B7658u;
inline constexpr unsigned rdata_008B7670 = 0x008B7670u;
inline constexpr unsigned rdata_008B79C0 = 0x008B79C0u;
inline constexpr unsigned rdata_008B79EC = 0x008B79ECu;
inline constexpr unsigned rdata_008B7A14 = 0x008B7A14u;
inline constexpr unsigned rdata_008B7A20 = 0x008B7A20u;
inline constexpr unsigned rdata_008B7A2C = 0x008B7A2Cu;
inline constexpr unsigned rdata_008B7A34 = 0x008B7A34u;
inline constexpr unsigned rdata_008B7A40 = 0x008B7A40u;
inline constexpr unsigned rdata_008B7A64 = 0x008B7A64u;
inline constexpr unsigned rdata_008B7A74 = 0x008B7A74u;
inline constexpr unsigned rdata_008B7A78 = 0x008B7A78u;
inline constexpr unsigned rdata_008B7A84 = 0x008B7A84u;
inline constexpr unsigned rdata_008B7A90 = 0x008B7A90u;
inline constexpr unsigned rdata_008B7AB8 = 0x008B7AB8u;
inline constexpr unsigned rdata_008B7AC8 = 0x008B7AC8u;
inline constexpr unsigned rdata_008B7AD8 = 0x008B7AD8u;
inline constexpr unsigned rdata_008B7AEC = 0x008B7AECu;
inline constexpr unsigned rdata_008B7AF4 = 0x008B7AF4u;
inline constexpr unsigned rdata_008B7B08 = 0x008B7B08u;
inline constexpr unsigned rdata_008B7B10 = 0x008B7B10u;
inline constexpr unsigned rdata_008B7B20 = 0x008B7B20u;
inline constexpr unsigned rdata_008B7B28 = 0x008B7B28u;
inline constexpr unsigned rdata_008B7B3C = 0x008B7B3Cu;
inline constexpr unsigned rdata_008B7B54 = 0x008B7B54u;
inline constexpr unsigned rdata_008B7B60 = 0x008B7B60u;
inline constexpr unsigned rdata_008B7B70 = 0x008B7B70u;
inline constexpr unsigned rdata_008B7B80 = 0x008B7B80u;
inline constexpr unsigned rdata_008B7B8C = 0x008B7B8Cu;
inline constexpr unsigned rdata_008B7B9C = 0x008B7B9Cu;
inline constexpr unsigned rdata_008B7BB0 = 0x008B7BB0u;
inline constexpr unsigned rdata_008B7BC0 = 0x008B7BC0u;
inline constexpr unsigned rdata_008B7BD0 = 0x008B7BD0u;
inline constexpr unsigned rdata_008B7BE4 = 0x008B7BE4u;
inline constexpr unsigned rdata_008B7BF0 = 0x008B7BF0u;
inline constexpr unsigned rdata_008B7BFC = 0x008B7BFCu;
inline constexpr unsigned rdata_008B7C08 = 0x008B7C08u;
inline constexpr unsigned rdata_008B7C18 = 0x008B7C18u;
inline constexpr unsigned rdata_008B7C28 = 0x008B7C28u;
inline constexpr unsigned rdata_008B7C3C = 0x008B7C3Cu;
inline constexpr unsigned rdata_008B7C50 = 0x008B7C50u;
inline constexpr unsigned rdata_008B7C5C = 0x008B7C5Cu;
inline constexpr unsigned rdata_008B7C68 = 0x008B7C68u;
inline constexpr unsigned rdata_008B7C78 = 0x008B7C78u;
inline constexpr unsigned rdata_008B7C8C = 0x008B7C8Cu;
inline constexpr unsigned rdata_008B7C9C = 0x008B7C9Cu;
inline constexpr unsigned rdata_008B7CA8 = 0x008B7CA8u;
inline constexpr unsigned rdata_008B7CB8 = 0x008B7CB8u;
inline constexpr unsigned rdata_008B7CC8 = 0x008B7CC8u;
inline constexpr unsigned rdata_008B7CD8 = 0x008B7CD8u;
inline constexpr unsigned rdata_008B7CE4 = 0x008B7CE4u;
inline constexpr unsigned rdata_008B7CF4 = 0x008B7CF4u;
inline constexpr unsigned rdata_008B7D00 = 0x008B7D00u;
inline constexpr unsigned rdata_008B7D0C = 0x008B7D0Cu;
inline constexpr unsigned rdata_008B7D18 = 0x008B7D18u;
inline constexpr unsigned rdata_008B7D24 = 0x008B7D24u;
inline constexpr unsigned rdata_008B7D34 = 0x008B7D34u;
inline constexpr unsigned rdata_008B7D3C = 0x008B7D3Cu;
inline constexpr unsigned rdata_008B7D74 = 0x008B7D74u;
inline constexpr unsigned rdata_008B7D94 = 0x008B7D94u;
inline constexpr unsigned rdata_008B7DA0 = 0x008B7DA0u;
inline constexpr unsigned rdata_008B7DB0 = 0x008B7DB0u;
inline constexpr unsigned rdata_008B7DBC = 0x008B7DBCu;
inline constexpr unsigned rdata_008B7DD8 = 0x008B7DD8u;
inline constexpr unsigned rdata_008B7DF8 = 0x008B7DF8u;
inline constexpr unsigned rdata_008B7E84 = 0x008B7E84u;
inline constexpr unsigned rdata_008B7EF8 = 0x008B7EF8u;
inline constexpr unsigned rdata_008B7F44 = 0x008B7F44u;
inline constexpr unsigned rdata_008B7F8C = 0x008B7F8Cu;
inline constexpr unsigned rdata_008B7FA0 = 0x008B7FA0u;
inline constexpr unsigned rdata_008B801C = 0x008B801Cu;
inline constexpr unsigned rdata_008B8034 = 0x008B8034u;
inline constexpr unsigned rdata_008B8044 = 0x008B8044u;
inline constexpr unsigned rdata_008B8054 = 0x008B8054u;
inline constexpr unsigned rdata_008C2714 = 0x008C2714u;
inline constexpr unsigned rdata_008C67D4 = 0x008C67D4u;
inline constexpr unsigned rdata_008C67DC = 0x008C67DCu;
inline constexpr unsigned rdata_008C67EC = 0x008C67ECu;
inline constexpr unsigned data_008F3220 = 0x008F3220u;
inline constexpr unsigned data_008F3224 = 0x008F3224u;
inline constexpr unsigned data_008F3228 = 0x008F3228u;
inline constexpr unsigned data_008F3254 = 0x008F3254u;
inline constexpr unsigned data_008F325C = 0x008F325Cu;
inline constexpr unsigned data_008F3260 = 0x008F3260u;
inline constexpr unsigned data_008F3264 = 0x008F3264u;
inline constexpr unsigned data_008F3268 = 0x008F3268u;
inline constexpr unsigned data_008F326C = 0x008F326Cu;
inline constexpr unsigned data_008F3274 = 0x008F3274u;
inline constexpr unsigned data_008F3278 = 0x008F3278u;
inline constexpr unsigned data_008F327C = 0x008F327Cu;
inline constexpr unsigned data_008F3280 = 0x008F3280u;
inline constexpr unsigned data_008F3284 = 0x008F3284u;
inline constexpr unsigned data_008F3288 = 0x008F3288u;
inline constexpr unsigned data_008F32B4 = 0x008F32B4u;
inline constexpr unsigned data_008F32BC = 0x008F32BCu;
inline constexpr unsigned data_008F32FC = 0x008F32FCu;
inline constexpr unsigned data_008F3300 = 0x008F3300u;
inline constexpr unsigned data_008F3320 = 0x008F3320u;
inline constexpr unsigned data_008F3378 = 0x008F3378u;
inline constexpr unsigned data_008F3384 = 0x008F3384u;
inline constexpr unsigned data_008F3390 = 0x008F3390u;
inline constexpr unsigned data_008F339C = 0x008F339Cu;
inline constexpr unsigned data_008F33D8 = 0x008F33D8u;
inline constexpr unsigned data_008F3738 = 0x008F3738u;
inline constexpr unsigned data_008F374C = 0x008F374Cu;
inline constexpr unsigned data_008F3750 = 0x008F3750u;
inline constexpr unsigned data_008F3790 = 0x008F3790u;
inline constexpr unsigned data_008F37D0 = 0x008F37D0u;
inline constexpr unsigned data_008F3810 = 0x008F3810u;
inline constexpr unsigned data_008F3948 = 0x008F3948u;
inline constexpr unsigned data_008F399C = 0x008F399Cu;
inline constexpr unsigned data_008F3A24 = 0x008F3A24u;
inline constexpr unsigned data_008F3AA8 = 0x008F3AA8u;
inline constexpr unsigned data_008F3AAC = 0x008F3AACu;
inline constexpr unsigned data_008F3AB0 = 0x008F3AB0u;
inline constexpr unsigned data_008F3C1C = 0x008F3C1Cu;
inline constexpr unsigned data_008F3C40 = 0x008F3C40u;
inline constexpr unsigned data_008F3C48 = 0x008F3C48u;
inline constexpr unsigned data_008F3C4C = 0x008F3C4Cu;
inline constexpr unsigned data_008F3C50 = 0x008F3C50u;
inline constexpr unsigned data_008F4000 = 0x008F4000u;
inline constexpr unsigned data_008F4004 = 0x008F4004u;
inline constexpr unsigned data_008F41C0 = 0x008F41C0u;
inline constexpr unsigned data_008F41C4 = 0x008F41C4u;
inline constexpr unsigned data_008F41CC = 0x008F41CCu;
inline constexpr unsigned data_008F41F8 = 0x008F41F8u;
inline constexpr unsigned data_008F42BC = 0x008F42BCu;
inline constexpr unsigned data_008F42C0 = 0x008F42C0u;
inline constexpr unsigned data_008F42EC = 0x008F42ECu;
inline constexpr unsigned data_008F430C = 0x008F430Cu;
inline constexpr unsigned data_008F4310 = 0x008F4310u;
inline constexpr unsigned data_008F4314 = 0x008F4314u;
inline constexpr unsigned data_008F4318 = 0x008F4318u;
inline constexpr unsigned data_008F48E8 = 0x008F48E8u;
inline constexpr unsigned data_008F5007 = 0x008F5007u;
inline constexpr unsigned data_008F5108 = 0x008F5108u;
inline constexpr unsigned data_008F5360 = 0x008F5360u;
inline constexpr unsigned data_008F56A4 = 0x008F56A4u;
inline constexpr unsigned data_008F56C4 = 0x008F56C4u;
inline constexpr unsigned data_008F578C = 0x008F578Cu;
inline constexpr unsigned data_008F5790 = 0x008F5790u;
inline constexpr unsigned data_008F5798 = 0x008F5798u;
inline constexpr unsigned data_008F579C = 0x008F579Cu;
inline constexpr unsigned data_008F57A0 = 0x008F57A0u;
inline constexpr unsigned data_008F57A4 = 0x008F57A4u;
inline constexpr unsigned data_008F57A8 = 0x008F57A8u;
inline constexpr unsigned data_008F57AC = 0x008F57ACu;
inline constexpr unsigned data_008F7ED4 = 0x008F7ED4u;
inline constexpr unsigned data_008F8688 = 0x008F8688u;
inline constexpr unsigned data_008F9414 = 0x008F9414u;
inline constexpr unsigned data_008F942C = 0x008F942Cu;
inline constexpr unsigned data_008FAE44 = 0x008FAE44u;
inline constexpr unsigned data_008FAE48 = 0x008FAE48u;
inline constexpr unsigned data_008FAE4C = 0x008FAE4Cu;
inline constexpr unsigned data_008FBC94 = 0x008FBC94u;
inline constexpr unsigned data_008FBD1C = 0x008FBD1Cu;
inline constexpr unsigned data_00902028 = 0x00902028u;
inline constexpr unsigned data_0090202C = 0x0090202Cu;
inline constexpr unsigned data_00902051 = 0x00902051u;
inline constexpr unsigned data_00902090 = 0x00902090u;
inline constexpr unsigned data_00904F94 = 0x00904F94u;
inline constexpr unsigned data_00905E24 = 0x00905E24u;
inline constexpr unsigned data_00905E28 = 0x00905E28u;
inline constexpr unsigned data_00905E2C = 0x00905E2Cu;
inline constexpr unsigned data_00905E30 = 0x00905E30u;
inline constexpr unsigned data_00905E34 = 0x00905E34u;
inline constexpr unsigned data_00905E38 = 0x00905E38u;
inline constexpr unsigned data_00905EA0 = 0x00905EA0u;
inline constexpr unsigned data_00905EA4 = 0x00905EA4u;
inline constexpr unsigned data_00905EA8 = 0x00905EA8u;
inline constexpr unsigned data_00905EAC = 0x00905EACu;
inline constexpr unsigned data_00905EB0 = 0x00905EB0u;
inline constexpr unsigned data_00905EB4 = 0x00905EB4u;
inline constexpr unsigned data_00905EB8 = 0x00905EB8u;
inline constexpr unsigned data_00905EBC = 0x00905EBCu;
inline constexpr unsigned data_00905EC0 = 0x00905EC0u;
inline constexpr unsigned data_00905EC4 = 0x00905EC4u;
inline constexpr unsigned data_00905EC8 = 0x00905EC8u;
inline constexpr unsigned data_00905ECC = 0x00905ECCu;
inline constexpr unsigned data_00905ED0 = 0x00905ED0u;
inline constexpr unsigned data_00905ED4 = 0x00905ED4u;
inline constexpr unsigned data_00905ED8 = 0x00905ED8u;
inline constexpr unsigned data_0090612C = 0x0090612Cu;
inline constexpr unsigned data_0090616C = 0x0090616Cu;
inline constexpr unsigned data_00906180 = 0x00906180u;
inline constexpr unsigned data_00906194 = 0x00906194u;
inline constexpr unsigned data_009061B0 = 0x009061B0u;
inline constexpr unsigned data_0090D31C = 0x0090D31Cu;
inline constexpr unsigned data_0090D324 = 0x0090D324u;
inline constexpr unsigned data_0090D328 = 0x0090D328u;
inline constexpr unsigned bss_00919DC8 = 0x00919DC8u;
inline constexpr unsigned bss_00919E00 = 0x00919E00u;
inline constexpr unsigned bss_0091A058 = 0x0091A058u;
inline constexpr unsigned bss_0091C1A8 = 0x0091C1A8u;
inline constexpr unsigned bss_0091C1AC = 0x0091C1ACu;
inline constexpr unsigned bss_0091C22C = 0x0091C22Cu;
inline constexpr unsigned bss_0091C24C = 0x0091C24Cu;
inline constexpr unsigned bss_0091C270 = 0x0091C270u;
inline constexpr unsigned bss_0091C2B0 = 0x0091C2B0u;
inline constexpr unsigned bss_0091C2B8 = 0x0091C2B8u;
inline constexpr unsigned bss_0091C2F8 = 0x0091C2F8u;
inline constexpr unsigned bss_0091C300 = 0x0091C300u;
inline constexpr unsigned bss_0091C340 = 0x0091C340u;
inline constexpr unsigned bss_0091C344 = 0x0091C344u;
inline constexpr unsigned bss_0091C348 = 0x0091C348u;
inline constexpr unsigned bss_0091C358 = 0x0091C358u;
inline constexpr unsigned bss_0091C35C = 0x0091C35Cu;
inline constexpr unsigned bss_0091C360 = 0x0091C360u;
inline constexpr unsigned bss_0091C368 = 0x0091C368u;
inline constexpr unsigned bss_0091C36C = 0x0091C36Cu;
inline constexpr unsigned bss_0091C370 = 0x0091C370u;
inline constexpr unsigned bss_0091C374 = 0x0091C374u;
inline constexpr unsigned bss_0091C37C = 0x0091C37Cu;
inline constexpr unsigned bss_0091C388 = 0x0091C388u;
inline constexpr unsigned bss_0091C390 = 0x0091C390u;
inline constexpr unsigned bss_0091C9C0 = 0x0091C9C0u;
inline constexpr unsigned bss_0091CA00 = 0x0091CA00u;
inline constexpr unsigned bss_0091CA20 = 0x0091CA20u;
inline constexpr unsigned bss_0091CA24 = 0x0091CA24u;
inline constexpr unsigned bss_0091CA28 = 0x0091CA28u;
inline constexpr unsigned bss_0091CA2C = 0x0091CA2Cu;
inline constexpr unsigned bss_0091CA30 = 0x0091CA30u;
inline constexpr unsigned bss_0091CA34 = 0x0091CA34u;
inline constexpr unsigned bss_0091CA35 = 0x0091CA35u;
inline constexpr unsigned bss_0091CA38 = 0x0091CA38u;
inline constexpr unsigned bss_0091CA3C = 0x0091CA3Cu;
inline constexpr unsigned bss_0091CA40 = 0x0091CA40u;
inline constexpr unsigned bss_0091CA44 = 0x0091CA44u;
inline constexpr unsigned bss_0091CA48 = 0x0091CA48u;
inline constexpr unsigned bss_0091CA50 = 0x0091CA50u;
inline constexpr unsigned bss_0091CA54 = 0x0091CA54u;
inline constexpr unsigned bss_0091CA5C = 0x0091CA5Cu;
inline constexpr unsigned bss_0091CA64 = 0x0091CA64u;
inline constexpr unsigned bss_0091CA65 = 0x0091CA65u;
inline constexpr unsigned bss_0091CA68 = 0x0091CA68u;
inline constexpr unsigned bss_0091CA6C = 0x0091CA6Cu;
inline constexpr unsigned bss_0091CA6D = 0x0091CA6Du;
inline constexpr unsigned bss_0091CA6E = 0x0091CA6Eu;
inline constexpr unsigned bss_0091CA6F = 0x0091CA6Fu;
inline constexpr unsigned bss_0091CA70 = 0x0091CA70u;
inline constexpr unsigned bss_0091CA71 = 0x0091CA71u;
inline constexpr unsigned bss_0091CA74 = 0x0091CA74u;
inline constexpr unsigned bss_0091CA78 = 0x0091CA78u;
inline constexpr unsigned bss_0091CA7C = 0x0091CA7Cu;
inline constexpr unsigned bss_0091CA80 = 0x0091CA80u;
inline constexpr unsigned bss_0091CA84 = 0x0091CA84u;
inline constexpr unsigned bss_0091CA85 = 0x0091CA85u;
inline constexpr unsigned bss_0091CA86 = 0x0091CA86u;
inline constexpr unsigned bss_0091CA87 = 0x0091CA87u;
inline constexpr unsigned bss_0091CA88 = 0x0091CA88u;
inline constexpr unsigned bss_0091CA98 = 0x0091CA98u;
inline constexpr unsigned bss_0091CA9C = 0x0091CA9Cu;
inline constexpr unsigned bss_0091CAA0 = 0x0091CAA0u;
inline constexpr unsigned bss_0091CAA4 = 0x0091CAA4u;
inline constexpr unsigned bss_0091CAA8 = 0x0091CAA8u;
inline constexpr unsigned bss_0091CAAC = 0x0091CAACu;
inline constexpr unsigned bss_0091CACC = 0x0091CACCu;
inline constexpr unsigned bss_0091CAD4 = 0x0091CAD4u;
inline constexpr unsigned bss_0091CAD8 = 0x0091CAD8u;
inline constexpr unsigned bss_0091CAE0 = 0x0091CAE0u;
inline constexpr unsigned bss_0091CAE8 = 0x0091CAE8u;
inline constexpr unsigned bss_0091CB08 = 0x0091CB08u;
inline constexpr unsigned bss_0091CB0C = 0x0091CB0Cu;
inline constexpr unsigned bss_0091CB18 = 0x0091CB18u;
inline constexpr unsigned bss_0091CB1C = 0x0091CB1Cu;
inline constexpr unsigned bss_0091CBA4 = 0x0091CBA4u;
inline constexpr unsigned bss_0091CBE0 = 0x0091CBE0u;
inline constexpr unsigned bss_0091CC14 = 0x0091CC14u;
inline constexpr unsigned bss_0091CC24 = 0x0091CC24u;
inline constexpr unsigned bss_0091CC28 = 0x0091CC28u;
inline constexpr unsigned bss_0091CC38 = 0x0091CC38u;
inline constexpr unsigned bss_0091CC5C = 0x0091CC5Cu;
inline constexpr unsigned bss_0091CC80 = 0x0091CC80u;
inline constexpr unsigned bss_0091CCA8 = 0x0091CCA8u;
inline constexpr unsigned bss_0091CCAC = 0x0091CCACu;
inline constexpr unsigned bss_0091CCB0 = 0x0091CCB0u;
inline constexpr unsigned bss_0091CCB4 = 0x0091CCB4u;
inline constexpr unsigned bss_0091CCB8 = 0x0091CCB8u;
inline constexpr unsigned bss_0091CCBC = 0x0091CCBCu;
inline constexpr unsigned bss_0091CF00 = 0x0091CF00u;
inline constexpr unsigned bss_0091CF08 = 0x0091CF08u;
inline constexpr unsigned bss_0091CF2C = 0x0091CF2Cu;
inline constexpr unsigned bss_0091CF30 = 0x0091CF30u;
inline constexpr unsigned bss_0091CF34 = 0x0091CF34u;
inline constexpr unsigned bss_0091CF40 = 0x0091CF40u;
inline constexpr unsigned bss_0091CF41 = 0x0091CF41u;
inline constexpr unsigned bss_0091CF44 = 0x0091CF44u;
inline constexpr unsigned bss_0091CF48 = 0x0091CF48u;
inline constexpr unsigned bss_0091CF4C = 0x0091CF4Cu;
inline constexpr unsigned bss_0091CF50 = 0x0091CF50u;
inline constexpr unsigned bss_0091CF54 = 0x0091CF54u;
inline constexpr unsigned bss_0091CF5C = 0x0091CF5Cu;
inline constexpr unsigned bss_0091CF64 = 0x0091CF64u;
inline constexpr unsigned bss_0091CF6C = 0x0091CF6Cu;
inline constexpr unsigned bss_0091CF70 = 0x0091CF70u;
inline constexpr unsigned bss_0091CF74 = 0x0091CF74u;
inline constexpr unsigned bss_0091CF78 = 0x0091CF78u;
inline constexpr unsigned bss_0091CF7C = 0x0091CF7Cu;
inline constexpr unsigned bss_0091CF80 = 0x0091CF80u;
inline constexpr unsigned bss_0091CF84 = 0x0091CF84u;
inline constexpr unsigned bss_0091CF88 = 0x0091CF88u;
inline constexpr unsigned bss_0091CF98 = 0x0091CF98u;
inline constexpr unsigned bss_0091CF9C = 0x0091CF9Cu;
inline constexpr unsigned bss_0091CFA0 = 0x0091CFA0u;
inline constexpr unsigned bss_0091CFA4 = 0x0091CFA4u;
inline constexpr unsigned bss_0091CFA8 = 0x0091CFA8u;
inline constexpr unsigned bss_0091CFAC = 0x0091CFACu;
inline constexpr unsigned bss_0091CFB0 = 0x0091CFB0u;
inline constexpr unsigned bss_0091CFB4 = 0x0091CFB4u;
inline constexpr unsigned bss_0091CFB8 = 0x0091CFB8u;
inline constexpr unsigned bss_0091CFB9 = 0x0091CFB9u;
inline constexpr unsigned bss_0091D218 = 0x0091D218u;
inline constexpr unsigned bss_0091D21C = 0x0091D21Cu;
inline constexpr unsigned bss_0091D220 = 0x0091D220u;
inline constexpr unsigned bss_0091D260 = 0x0091D260u;
inline constexpr unsigned bss_0091D261 = 0x0091D261u;
inline constexpr unsigned bss_0091D264 = 0x0091D264u;
inline constexpr unsigned bss_0091D268 = 0x0091D268u;
inline constexpr unsigned bss_0091D26C = 0x0091D26Cu;
inline constexpr unsigned bss_0091D3CC = 0x0091D3CCu;
inline constexpr unsigned bss_0091D3D0 = 0x0091D3D0u;
inline constexpr unsigned bss_0091D3D1 = 0x0091D3D1u;
inline constexpr unsigned bss_0091D3D2 = 0x0091D3D2u;
inline constexpr unsigned bss_0091D3D4 = 0x0091D3D4u;
inline constexpr unsigned bss_0091D484 = 0x0091D484u;
inline constexpr unsigned bss_0091D4A8 = 0x0091D4A8u;
inline constexpr unsigned bss_0091D8D0 = 0x0091D8D0u;
inline constexpr unsigned bss_0091D8D8 = 0x0091D8D8u;
inline constexpr unsigned bss_0091D8EC = 0x0091D8ECu;
inline constexpr unsigned bss_0091D8FC = 0x0091D8FCu;
inline constexpr unsigned bss_0091D904 = 0x0091D904u;
inline constexpr unsigned bss_0091D90C = 0x0091D90Cu;
inline constexpr unsigned bss_0091D910 = 0x0091D910u;
inline constexpr unsigned bss_0091D914 = 0x0091D914u;
inline constexpr unsigned bss_0091DCF4 = 0x0091DCF4u;
inline constexpr unsigned bss_0091DCF8 = 0x0091DCF8u;
inline constexpr unsigned bss_0091DCFC = 0x0091DCFCu;
inline constexpr unsigned bss_0091DD00 = 0x0091DD00u;
inline constexpr unsigned bss_0091DD04 = 0x0091DD04u;
inline constexpr unsigned bss_0091DD08 = 0x0091DD08u;
inline constexpr unsigned bss_0091DD0C = 0x0091DD0Cu;
inline constexpr unsigned bss_0091DD1C = 0x0091DD1Cu;
inline constexpr unsigned bss_0091DD2C = 0x0091DD2Cu;
inline constexpr unsigned bss_0091DD3C = 0x0091DD3Cu;
inline constexpr unsigned bss_0091F420 = 0x0091F420u;
inline constexpr unsigned bss_0091F424 = 0x0091F424u;
inline constexpr unsigned bss_0091F42C = 0x0091F42Cu;
inline constexpr unsigned bss_009257F8 = 0x009257F8u;
inline constexpr unsigned bss_0092609C = 0x0092609Cu;
inline constexpr unsigned bss_009260B8 = 0x009260B8u;
inline constexpr unsigned bss_0092612C = 0x0092612Cu;
inline constexpr unsigned bss_00938368 = 0x00938368u;
inline constexpr unsigned bss_0093836C = 0x0093836Cu;
inline constexpr unsigned bss_00938370 = 0x00938370u;
inline constexpr unsigned bss_00938374 = 0x00938374u;
inline constexpr unsigned bss_00938378 = 0x00938378u;
inline constexpr unsigned bss_0093837C = 0x0093837Cu;
inline constexpr unsigned bss_00938380 = 0x00938380u;
inline constexpr unsigned bss_00938384 = 0x00938384u;
inline constexpr unsigned bss_00938388 = 0x00938388u;
inline constexpr unsigned bss_0093838C = 0x0093838Cu;
inline constexpr unsigned bss_00938390 = 0x00938390u;
inline constexpr unsigned bss_00938394 = 0x00938394u;
inline constexpr unsigned bss_00938398 = 0x00938398u;
inline constexpr unsigned bss_0093DBF0 = 0x0093DBF0u;
inline constexpr unsigned bss_0093DBF4 = 0x0093DBF4u;
inline constexpr unsigned bss_0093DBF8 = 0x0093DBF8u;
inline constexpr unsigned bss_0093DBFC = 0x0093DBFCu;
inline constexpr unsigned bss_0093DC00 = 0x0093DC00u;
inline constexpr unsigned bss_0093DD0C = 0x0093DD0Cu;
inline constexpr unsigned bss_0093DE10 = 0x0093DE10u;
inline constexpr unsigned bss_0093DE14 = 0x0093DE14u;
inline constexpr unsigned bss_0093DE18 = 0x0093DE18u;
inline constexpr unsigned bss_0093DE1C = 0x0093DE1Cu;
inline constexpr unsigned group_00982974 = 0x00982974u;
inline constexpr unsigned bss_00982974 = 0x00982974u;
inline constexpr unsigned bss_00982988 = 0x00982988u;
inline constexpr unsigned bss_00982A00 = 0x00982A00u;
inline constexpr unsigned bss_00982A04 = 0x00982A04u;
inline constexpr unsigned bss_00982A08 = 0x00982A08u;
inline constexpr unsigned bss_00982A0C = 0x00982A0Cu;
inline constexpr unsigned bss_00982A10 = 0x00982A10u;
inline constexpr unsigned bss_00982C30 = 0x00982C30u;
inline constexpr unsigned bss_00982C31 = 0x00982C31u;
inline constexpr unsigned bss_00982C48 = 0x00982C48u;
inline constexpr unsigned bss_00982C50 = 0x00982C50u;
inline constexpr unsigned bss_00982C51 = 0x00982C51u;
inline constexpr unsigned bss_00982C98 = 0x00982C98u;
inline constexpr unsigned bss_00982C9C = 0x00982C9Cu;
inline constexpr unsigned bss_00982CCC = 0x00982CCCu;
inline constexpr unsigned bss_00982D20 = 0x00982D20u;
inline constexpr unsigned bss_009883C8 = 0x009883C8u;
inline constexpr unsigned bss_009883CC = 0x009883CCu;
inline constexpr unsigned bss_009883D0 = 0x009883D0u;
inline constexpr unsigned bss_009883D4 = 0x009883D4u;
inline constexpr unsigned bss_009883D8 = 0x009883D8u;
inline constexpr unsigned bss_009883DC = 0x009883DCu;
inline constexpr unsigned bss_009883E0 = 0x009883E0u;
inline constexpr unsigned bss_009883E4 = 0x009883E4u;
inline constexpr unsigned bss_009883E8 = 0x009883E8u;
inline constexpr unsigned bss_009883EC = 0x009883ECu;
inline constexpr unsigned bss_009883F0 = 0x009883F0u;
inline constexpr unsigned bss_009883F4 = 0x009883F4u;
inline constexpr unsigned bss_009883F8 = 0x009883F8u;
inline constexpr unsigned bss_009883FC = 0x009883FCu;
inline constexpr unsigned bss_00988400 = 0x00988400u;
inline constexpr unsigned bss_00988404 = 0x00988404u;
inline constexpr unsigned bss_00988408 = 0x00988408u;
inline constexpr unsigned bss_0098840C = 0x0098840Cu;
inline constexpr unsigned bss_00988410 = 0x00988410u;
inline constexpr unsigned bss_00988414 = 0x00988414u;
inline constexpr unsigned bss_00988418 = 0x00988418u;
inline constexpr unsigned bss_0098841C = 0x0098841Cu;
inline constexpr unsigned bss_00988420 = 0x00988420u;
inline constexpr unsigned bss_00988424 = 0x00988424u;
inline constexpr unsigned bss_00988428 = 0x00988428u;
inline constexpr unsigned bss_0098842C = 0x0098842Cu;
inline constexpr unsigned bss_00988430 = 0x00988430u;
inline constexpr unsigned bss_00988434 = 0x00988434u;
inline constexpr unsigned bss_00988438 = 0x00988438u;
inline constexpr unsigned bss_009B0A84 = 0x009B0A84u;
inline constexpr unsigned bss_009B4C08 = 0x009B4C08u;
inline constexpr unsigned bss_009B5580 = 0x009B5580u;
inline constexpr unsigned bss_009B92B0 = 0x009B92B0u;
inline constexpr unsigned bss_009B93E0 = 0x009B93E0u;
inline constexpr unsigned bss_009B9418 = 0x009B9418u;
inline constexpr unsigned bss_009B941C = 0x009B941Cu;
inline constexpr unsigned bss_009B9420 = 0x009B9420u;
inline constexpr unsigned bss_009B9424 = 0x009B9424u;
inline constexpr unsigned bss_009B9428 = 0x009B9428u;
inline constexpr unsigned bss_009B942C = 0x009B942Cu;
inline constexpr unsigned bss_009B9430 = 0x009B9430u;
inline constexpr unsigned bss_009B9434 = 0x009B9434u;
inline constexpr unsigned bss_009B9438 = 0x009B9438u;
inline constexpr unsigned bss_009B9E3C = 0x009B9E3Cu;
inline constexpr unsigned bss_009B9E48 = 0x009B9E48u;
inline constexpr unsigned bss_009B9E58 = 0x009B9E58u;
inline constexpr unsigned bss_009B9E5C = 0x009B9E5Cu;
inline constexpr unsigned bss_009B9E5D = 0x009B9E5Du;
inline constexpr unsigned bss_009B9E60 = 0x009B9E60u;
inline constexpr unsigned bss_009B9E68 = 0x009B9E68u;
inline constexpr unsigned bss_009B9E70 = 0x009B9E70u;
inline constexpr unsigned bss_009B9E74 = 0x009B9E74u;
inline constexpr unsigned bss_009B9E78 = 0x009B9E78u;
inline constexpr unsigned bss_009B9E79 = 0x009B9E79u;
inline constexpr unsigned bss_009B9E7A = 0x009B9E7Au;
inline constexpr unsigned bss_009B9E7B = 0x009B9E7Bu;
inline constexpr unsigned bss_009B9E80 = 0x009B9E80u;
inline constexpr unsigned bss_009B9E84 = 0x009B9E84u;
inline constexpr unsigned bss_009B9E88 = 0x009B9E88u;
inline constexpr unsigned bss_009B9E8C = 0x009B9E8Cu;
inline constexpr unsigned bss_009B9E8D = 0x009B9E8Du;
inline constexpr unsigned bss_009B9EB0 = 0x009B9EB0u;
inline constexpr unsigned bss_009B9EB1 = 0x009B9EB1u;
inline constexpr unsigned bss_009B9EB8 = 0x009B9EB8u;
inline constexpr unsigned bss_009BA088 = 0x009BA088u;
inline constexpr unsigned bss_009BA398 = 0x009BA398u;
inline constexpr unsigned bss_009BA39C = 0x009BA39Cu;
inline constexpr unsigned bss_009BA3A0 = 0x009BA3A0u;
inline constexpr unsigned bss_009BA9D0 = 0x009BA9D0u;
}  // namespace at

}  // namespace nfs::copy
