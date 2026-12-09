// The objects of the copy of the original's data owned by `camera`, by
// name: one `extern` declaration per label, of the type its definition has
// in bss.cpp, data.cpp, rdata.cpp, in `nfs::copy`. Code names an object
// here instead of its address in the original: `::nfs::copy::data_008EB1A8`
// for the whole object read with its own type, `NFS_AT(data_008EB290, 0x14)`
// for its address plus an offset (core/original.h). The definitions include
// this header, so a declaration that drifts from its definition does not
// compile. Written by scratchpad/item3/gen_copy.py.
#pragma once

#include "core/original_data/copy.h"

namespace nfs::copy {
extern float cameraDriveBlendTime __asm__("cameraDriveBlendTime");
// 0x8ccb1c: original list unwind action and FuncInfo.
struct __attribute__((packed)) Rdata_008CCB1C {
    int32_t next_state;
    NfsCodePtr action;
    uint32_t magic;
    int32_t max_state;
    NfsPtr unwind_map;
    uint32_t try_count;
    uint8_t unk_18[12];
};
static_assert(sizeof(Rdata_008CCB1C) == 36);
static_assert(offsetof(Rdata_008CCB1C, magic) == 8);
static_assert(offsetof(Rdata_008CCB1C, unwind_map) == 16);
extern NFS_COPY_READONLY Rdata_008CCB1C NFS_COPY_NAME(rdata_008CCB1C);

// 0x8cc440: original list unwind action and FuncInfo.
struct __attribute__((packed)) Rdata_008CC440 {
    int32_t next_state;
    NfsCodePtr action;
    uint32_t magic;
    int32_t max_state;
    NfsPtr unwind_map;
    uint32_t try_count;
    uint8_t unk_18[12];
};
static_assert(sizeof(Rdata_008CC440) == 36);
static_assert(offsetof(Rdata_008CC440, magic) == 8);
static_assert(offsetof(Rdata_008CC440, unwind_map) == 16);
extern NFS_COPY_READONLY Rdata_008CC440 NFS_COPY_NAME(rdata_008CC440);

// 0x008CCA44: 485B00 allocation cleanup followed by its FuncInfo.
// Signed state and map/action types follow the actual CRT EH readers.
struct __attribute__((packed)) Rdata_008CCA44 {
    int32_t next_state;
    NfsCodePtr action;
    uint32_t magic;
    int32_t max_state;
    NfsPtr unwind_map;
    uint32_t try_count;
    uint8_t unk_18[12];
};
static_assert(sizeof(Rdata_008CCA44) == 36);
static_assert(offsetof(Rdata_008CCA44, magic) == 8);
static_assert(offsetof(Rdata_008CCA44, unwind_map) == 16);
extern NFS_COPY_READONLY Rdata_008CCA44 NFS_COPY_NAME(rdata_008CCA44);

struct __attribute__((packed)) Bss_0091103A {
    uint8_t unk_00;
    uint8_t unk_01[21];
};
struct __attribute__((packed)) Group_00911038 {
    uint8_t bss_00911038;
    uint8_t bss_00911039;
    Bss_0091103A bss_0091103A;
};
struct __attribute__((packed)) Bss_00911060 {
    uint32_t unk_00[12];
    uint8_t unk_30[2];
};
struct __attribute__((packed)) Group_00911060 {
    Bss_00911060 bss_00911060;
    uint8_t bss_00911092;
    uint8_t bss_00911093;
};
struct __attribute__((packed)) Bss_00911094 {
    uint8_t unk_00;
    uint8_t unk_01[3];
};
struct __attribute__((packed)) Bss_009110B0 {
    float field_00;
    float field_04;
    float field_08;
    uint8_t unk_0C[4];
};
struct __attribute__((packed)) Bss_009110C8 {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_009110D8 {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_009110E8 {
    float field_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_009110F8 {
    float field_00;
    uint8_t unk_04[20];
};
struct __attribute__((packed)) Bss_009111EC {
    uint16_t unk_00;
    uint8_t unk_02[2];
};
struct __attribute__((packed)) Bss_00911200 {
    float field_00;
    float field_04;
    float field_08;
    uint8_t unk_0C[4];
};
struct __attribute__((packed)) Data_008ED5C0 {
    char field_00[9];
    uint8_t unk_09[2];
};
struct __attribute__((packed)) Data_008ED5CB {
    char field_00[6];
    uint8_t unk_06[47];
    uint32_t unk_35[14];
    uint8_t unk_6D[8];
    uint32_t unk_75[2];
    uint8_t unk_7D[8];
    uint32_t unk_85[2];
    uint8_t unk_8D[8];
    uint32_t unk_95[8];
    uint8_t unk_B5[64];
    uint32_t unk_F5[7];
    uint8_t unk_111[20];
    uint32_t unk_125[2];
    uint8_t unk_12D[8];
    uint32_t unk_135[2];
    uint8_t unk_13D[8];
    uint32_t unk_145[10];
    uint8_t unk_16D[8];
    uint32_t unk_175[9];
    uint8_t unk_199[12];
    uint32_t unk_1A5[9];
    uint8_t unk_1C9[12];
    uint32_t unk_1D5[18];
    uint8_t unk_21D[8];
    uint32_t unk_225[9];
    uint8_t unk_249[12];
    uint32_t unk_255[9];
    uint8_t unk_279[12];
    uint32_t unk_285[18];
    uint8_t unk_2CD[8];
    uint32_t unk_2D5[9];
    uint8_t unk_2F9[12];
    uint32_t unk_305[9];
    uint8_t unk_329[12];
    uint32_t unk_335[18];
    uint8_t unk_37D[8];
    uint32_t unk_385[9];
    uint8_t unk_3A9[12];
    uint32_t unk_3B5[9];
    uint8_t unk_3D9[12];
    uint32_t unk_3E5[18];
    uint8_t unk_42D[8];
    uint32_t unk_435[9];
    uint8_t unk_459[12];
    uint32_t unk_465[9];
    uint8_t unk_489[12];
    uint32_t unk_495[18];
    uint8_t unk_4DD[8];
    uint32_t unk_4E5[9];
    uint8_t unk_509[12];
    uint32_t unk_515[9];
    uint8_t unk_539[12];
    uint32_t unk_545[18];
    uint8_t unk_58D[8];
    uint32_t unk_595[9];
    uint8_t unk_5B9[12];
    uint32_t unk_5C5[9];
    uint8_t unk_5E9[12];
    uint32_t unk_5F5[18];
    uint8_t unk_63D[8];
    uint32_t unk_645[9];
    uint8_t unk_669[12];
    uint32_t unk_675[9];
    uint8_t unk_699[12];
    uint32_t unk_6A5[18];
    uint8_t unk_6ED[8];
    uint32_t unk_6F5[9];
    uint8_t unk_719[12];
    uint32_t unk_725[9];
    uint8_t unk_749[12];
    uint32_t unk_755[18];
    uint8_t unk_79D[8];
    uint32_t unk_7A5[9];
    uint8_t unk_7C9[12];
    uint32_t unk_7D5[9];
    uint8_t unk_7F9[12];
    uint32_t unk_805[12];
};
struct __attribute__((packed)) Group_008ED5C0 {
    Data_008ED5C0 data_008ED5C0;
    Data_008ED5CB data_008ED5CB;
};
using Data_008EDE00 = float[7];
using Data_008EDE1C = uint32_t[7];
using Data_008EDE38 = uint32_t[26];
struct __attribute__((packed)) Data_008EDEA8_Point {
    float input;
    float value;
};
static_assert(sizeof(Data_008EDEA8_Point) == 8);
static_assert(offsetof(Data_008EDEA8_Point, input) == 0);
static_assert(offsetof(Data_008EDEA8_Point, value) == 4);
struct __attribute__((packed)) Data_008EDEA8 {
    float field_00;
    uint32_t unk_04;
    Data_008EDEA8_Point curve_points[5];
};
static_assert(offsetof(Data_008EDEA8, curve_points) == 8);
static_assert(sizeof(Data_008EDEA8::curve_points) == 0x28);
static_assert(sizeof(Data_008EDEA8) == 0x30);
struct __attribute__((packed)) Data_008EDF1C {
    uint16_t unk_00;
    uint8_t unk_02[2];
    uint32_t unk_04;
    uint8_t unk_08[12];
};
struct __attribute__((packed)) Data_008EE000 {
    uint32_t words[6];
};
static_assert(sizeof(Data_008EE000) == 0x18);
// 0x00653790 reads interleaved float x/y pairs with stride eight.
// The literal Graph constructor count proves 2 points at 0x008EE02C.
struct __attribute__((packed)) Data_008EE02C {
    float points[4];
    uint32_t unk_10[5];
    NfsPtr field_24;
    uint32_t unk_28[4];
    NfsPtr field_38;
    uint32_t unk_3C[4];
    NfsPtr field_4C;
    uint32_t unk_50[4];
    NfsPtr field_60;
    uint32_t unk_64[4];
    NfsPtr field_74;
    uint32_t unk_78[4];
    NfsPtr field_88;
    uint32_t unk_8C[4];
    NfsPtr field_9C;
    uint32_t unk_A0[10];
    uint8_t unk_C8[12];
    uint32_t unk_D4[8];
};
struct __attribute__((packed)) Data_008EE128 {
    uint32_t unk_00;
    uint32_t unk_04[9];
};
struct __attribute__((packed)) Data_008EE168 {
    char field_00[5];
    uint8_t unk_05[3];
    uint32_t unk_08[2];
    uint8_t unk_10[8];
    uint32_t unk_18;
    uint32_t unk_1C[11];
};
struct __attribute__((packed)) Data_008EE1B0 {
    uint32_t unk_00;
    float field_04;
    uint32_t unk_08;
    float field_0C;
    NfsPtr field_10;
    uint8_t unk_14[12];
    uint32_t unk_20[24];
};
struct __attribute__((packed)) Data_008EE230 {
    uint32_t unk_00;
    float field_04;
    uint32_t unk_08;
    float field_0C;
    NfsPtr field_10;
};
struct __attribute__((packed)) Data_008EE244 {
    uint32_t unk_00;
    float field_04;
    uint32_t unk_08;
    float field_0C;
    NfsPtr field_10;
    uint8_t unk_14[8];
};
struct __attribute__((packed)) Data_008EE268 {
    float field_00;
    uint8_t unk_04[12];
    uint32_t unk_10;
    uint8_t unk_14[20];
    uint32_t unk_28;
    uint8_t unk_2C[12];
};
struct __attribute__((packed)) Data_008EE2B8 {
    float field_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Data_008EE2C8 {
    uint32_t unk_00;
    uint8_t unk_04[8];
    uint32_t unk_0C;
    uint8_t unk_10[16];
    uint32_t unk_20[2];
    float field_28;
    float field_2C;
    float field_30;
    uint32_t unk_34;
    uint32_t unk_38;
    uint32_t unk_3C;
    uint32_t unk_40;
    uint32_t unk_44;
};
struct __attribute__((packed)) Data_008EE318 {
    float field_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Data_008EE4B4 {
    uint32_t unk_00;
    uint32_t unk_04[2];
};
struct __attribute__((packed)) Data_008F8378 {
    float field_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Rdata_008945B4 {
    float field_00;
    uint32_t unk_04[4];
};
struct __attribute__((packed)) Rdata_008945C8 {
    float field_00;
    uint32_t unk_04[6];
    uint8_t unk_1C[2];
};
struct __attribute__((packed)) Rdata_008945E6 {
    uint8_t unk_00[2];
    float field_02;
    float field_06;
    char field_0A[5];
    uint8_t unk_0F[3];
    uint32_t unk_12;
};
struct __attribute__((packed)) Group_008945C8 {
    Rdata_008945C8 rdata_008945C8;
    Rdata_008945E6 rdata_008945E6;
};
struct __attribute__((packed)) Rdata_00894604 {
    float field_00;
    uint32_t unk_04;
};
struct __attribute__((packed)) Rdata_00894648 {
    float field_00;
    uint32_t unk_04[3];
};
using Rdata_00894658 = float[2];
using Rdata_00894660 = float[6];
struct __attribute__((packed)) Rdata_008946A4 {
    float field_00;
    uint32_t unk_04[13];
};
struct __attribute__((packed)) Rdata_008946DC {
    float field_00;
    uint32_t unk_04[2];
    uint8_t unk_0C[3];
};
struct __attribute__((packed)) Rdata_008946EB {
    char field_00[6];
    uint8_t unk_06[3];
    uint32_t unk_09[8];
};
struct __attribute__((packed)) Group_008946DC {
    Rdata_008946DC rdata_008946DC;
    Rdata_008946EB rdata_008946EB;
};
struct __attribute__((packed)) Rdata_00894714 {
    float field_00[4];
    uint8_t unk_10[3];
};
struct __attribute__((packed)) Rdata_00894727 {
    uint8_t unk_00;
    uint32_t unk_01;
    float field_05;
    uint32_t unk_09;
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_00894737 {
    char field_00[14];
    uint8_t unk_0E[3];
    uint32_t unk_11;
};
struct __attribute__((packed)) Group_00894714 {
    Rdata_00894714 rdata_00894714;
    Rdata_00894727 rdata_00894727;
    Rdata_00894737 rdata_00894737;
};
using Rdata_0089474C = uint32_t[3];
using Rdata_00894758 = uint32_t[3];
using Rdata_00894764 = uint32_t[3];
struct __attribute__((packed)) Rdata_00894780 {
    float field_00;
    uint32_t unk_04[4];
    uint8_t unk_14[20];
    uint32_t unk_28[2];
};
struct __attribute__((packed)) Rdata_008947B0 {
    float field_00;
    uint32_t unk_04[3];
};
struct __attribute__((packed)) Rdata_008947C4 {
    float field_00;
    uint8_t unk_04[2];
};
struct __attribute__((packed)) Rdata_008947CA {
    char field_00[15];
    uint8_t unk_0F[3];
    uint32_t unk_12[4];
};
struct __attribute__((packed)) Group_008947C4 {
    Rdata_008947C4 rdata_008947C4;
    Rdata_008947CA rdata_008947CA;
};
struct __attribute__((packed)) Rdata_008947FC {
    float field_00;
    uint8_t unk_04[8];
    uint32_t unk_0C[5];
};
struct __attribute__((packed)) Rdata_0089490C {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_00894920 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_00894930 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_00894B6C {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_00894C70 {
    char field_00[17];
    uint8_t field_11;
    uint8_t field_12;
    uint8_t field_13;
};
using Rdata_00894CC8 = NfsCodePtr[36];
using Rdata_00894D60 = NfsCodePtr[36];
struct __attribute__((packed)) Rdata_00894DF0 {
    float field_00;
    char field_04[11];
    uint8_t unk_0F[1];
};
using Rdata_00894EE0 = NfsCodePtr[54];
struct __attribute__((packed)) Rdata_00894FC0 {
    char field_00[5];
    uint8_t unk_05[2];
    uint8_t unk_07;
};
struct __attribute__((packed)) Rdata_00894FC8 {
    char field_00[7];
    uint8_t unk_07;
    uint32_t unk_08;
};
struct __attribute__((packed)) Rdata_00894FD4 {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_00894FE0 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_00894FFC {
    char field_00[17];
    uint8_t field_11;
    uint8_t field_12;
    uint8_t field_13;
};
using Rdata_00895028 = NfsCodePtr[12];
struct __attribute__((packed)) Rdata_008950C0 {
    float field_00;
    char field_04[5];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_00895104 {
    char field_00[9];
    uint8_t unk_09[3];
    NfsCodePtr field_0C;
};
using Rdata_00895238 = NfsCodePtr[11];
struct __attribute__((packed)) Rdata_00895264 {
    char field_00[22];
    uint8_t field_16;
    uint8_t field_17;
};
struct __attribute__((packed)) Group_008CC0C0 {
    uint8_t removed_00[4];  // с 0x008CC0C0: снято 372 байт (removed.txt)
};
struct __attribute__((packed)) Group_008CC234 {
    uint8_t removed_00[4];  // с 0x008CC234: снято 36 байт (removed.txt)
};
struct __attribute__((packed)) Group_008CC258 {
    uint8_t removed_00[12];  // с 0x008CC258: снято 60 байт (removed.txt)
};
struct __attribute__((packed)) Group_008CC294 {
    uint8_t removed_00[4];  // с 0x008CC294: снято 36 байт (removed.txt)
};
struct __attribute__((packed)) Group_008CC2B8 {
    uint8_t removed_00[4];  // с 0x008CC2B8: снято 676 байт (removed.txt)
};
struct __attribute__((packed)) Group_008CC55C {
    uint8_t removed_00[4];  // с 0x008CC55C: снято 36 байт (removed.txt)
};
struct __attribute__((packed)) Group_008CC580 {
    uint8_t removed_00[12];  // с 0x008CC580: снято 60 байт (removed.txt)
};
struct __attribute__((packed)) Group_008CC5BC {
    uint8_t removed_00[4];  // с 0x008CC5BC: снято 36 байт (removed.txt)
};
struct __attribute__((packed)) Group_008CC5E0 {
    uint8_t removed_00[12];  // с 0x008CC5E0: снято 60 байт (removed.txt)
};
struct __attribute__((packed)) Group_008CC61C {
    uint8_t removed_00[4];  // с 0x008CC61C: снято 36 байт (removed.txt)
};
struct __attribute__((packed)) Group_008CC67C {
    uint8_t removed_00[12];  // с 0x008CC67C: снято 2540 байт (removed.txt)
};
extern NFS_COPY_READONLY Rdata_008945B4 rdata_008945B4 __asm__("rdata_008945B4");
extern NFS_COPY_READONLY Rdata_008945C8 rdata_008945C8 __asm__("rdata_008945C8");
extern NFS_COPY_READONLY Rdata_008945E6 rdata_008945E6 __asm__("rdata_008945E6");
extern NFS_COPY_READONLY Rdata_00894604 rdata_00894604 __asm__("rdata_00894604");
extern NFS_COPY_READONLY float rdata_0089460C __asm__("rdata_0089460C");
extern NFS_COPY_READONLY float rdata_00894610 __asm__("rdata_00894610");
extern NFS_COPY_READONLY Rdata_00894648 rdata_00894648 __asm__("rdata_00894648");
extern NFS_COPY_READONLY Rdata_00894658 rdata_00894658 __asm__("rdata_00894658");
extern NFS_COPY_READONLY Rdata_00894660 rdata_00894660 __asm__("rdata_00894660");
extern NFS_COPY_READONLY Rdata_008946A4 rdata_008946A4 __asm__("rdata_008946A4");
extern NFS_COPY_READONLY Rdata_008946DC rdata_008946DC __asm__("rdata_008946DC");
extern NFS_COPY_READONLY Rdata_008946EB rdata_008946EB __asm__("rdata_008946EB");
extern NFS_COPY_READONLY Rdata_00894714 rdata_00894714 __asm__("rdata_00894714");
extern NFS_COPY_READONLY Rdata_00894727 rdata_00894727 __asm__("rdata_00894727");
extern NFS_COPY_READONLY Rdata_00894737 rdata_00894737 __asm__("rdata_00894737");
extern NFS_COPY_READONLY Rdata_0089474C rdata_0089474C __asm__("rdata_0089474C");
extern NFS_COPY_READONLY Rdata_00894758 rdata_00894758 __asm__("rdata_00894758");
extern NFS_COPY_READONLY Rdata_00894764 rdata_00894764 __asm__("rdata_00894764");
extern NFS_COPY_READONLY Rdata_00894780 rdata_00894780 __asm__("rdata_00894780");
extern NFS_COPY_READONLY Rdata_008947B0 rdata_008947B0 __asm__("rdata_008947B0");
extern NFS_COPY_READONLY float rdata_008947C0 __asm__("rdata_008947C0");
extern NFS_COPY_READONLY Rdata_008947C4 rdata_008947C4 __asm__("rdata_008947C4");
extern NFS_COPY_READONLY Rdata_008947CA rdata_008947CA __asm__("rdata_008947CA");
extern NFS_COPY_READONLY float rdata_008947EC __asm__("rdata_008947EC");
extern NFS_COPY_READONLY float rdata_008947F0 __asm__("rdata_008947F0");
extern NFS_COPY_READONLY float rdata_008947F4 __asm__("rdata_008947F4");
extern NFS_COPY_READONLY float rdata_008947F8 __asm__("rdata_008947F8");
extern NFS_COPY_READONLY Rdata_008947FC rdata_008947FC __asm__("rdata_008947FC");
extern NFS_COPY_READONLY Rdata_0089490C rdata_0089490C __asm__("rdata_0089490C");
extern NFS_COPY_READONLY Rdata_00894920 rdata_00894920 __asm__("rdata_00894920");
extern NFS_COPY_READONLY Rdata_00894930 rdata_00894930 __asm__("rdata_00894930");
extern NFS_COPY_READONLY Rdata_00894B6C rdata_00894B6C __asm__("rdata_00894B6C");
extern NFS_COPY_READONLY float rdata_00894C18 __asm__("rdata_00894C18");
extern NFS_COPY_READONLY Rdata_00894C70 rdata_00894C70 __asm__("rdata_00894C70");
extern NFS_COPY_READONLY Rdata_00894CC8 rdata_00894CC8 __asm__("rdata_00894CC8");
extern NFS_COPY_READONLY Rdata_00894D60 rdata_00894D60 __asm__("rdata_00894D60");
extern NFS_COPY_READONLY Rdata_00894DF0 rdata_00894DF0 __asm__("rdata_00894DF0");
extern NFS_COPY_READONLY float rdata_00894EDC __asm__("rdata_00894EDC");
extern NFS_COPY_READONLY Rdata_00894EE0 rdata_00894EE0 __asm__("rdata_00894EE0");
extern NFS_COPY_READONLY Rdata_00894FC0 rdata_00894FC0 __asm__("rdata_00894FC0");
extern NFS_COPY_READONLY Rdata_00894FC8 rdata_00894FC8 __asm__("rdata_00894FC8");
extern NFS_COPY_READONLY Rdata_00894FD4 rdata_00894FD4 __asm__("rdata_00894FD4");
extern NFS_COPY_READONLY Rdata_00894FE0 rdata_00894FE0 __asm__("rdata_00894FE0");
extern NFS_COPY_READONLY Rdata_00894FFC rdata_00894FFC __asm__("rdata_00894FFC");
extern NFS_COPY_READONLY float rdata_00895010 __asm__("rdata_00895010");
extern NFS_COPY_READONLY float rdata_00895014 __asm__("rdata_00895014");
extern NFS_COPY_READONLY Rdata_00895028 rdata_00895028 __asm__("rdata_00895028");
extern NFS_COPY_READONLY float rdata_00895078 __asm__("rdata_00895078");
extern NFS_COPY_READONLY Rdata_008950C0 rdata_008950C0 __asm__("rdata_008950C0");
extern NFS_COPY_READONLY Rdata_00895104 rdata_00895104 __asm__("rdata_00895104");
extern NFS_COPY_READONLY Rdata_00895238 rdata_00895238 __asm__("rdata_00895238");
extern NFS_COPY_READONLY Rdata_00895264 rdata_00895264 __asm__("rdata_00895264");
extern NFS_COPY_READONLY float rdata_00895288 __asm__("rdata_00895288");
extern NFS_COPY_READONLY float rdata_00895290 __asm__("rdata_00895290");
extern NFS_COPY_READONLY float rdata_00895294 __asm__("rdata_00895294");
extern Data_008ED5C0 data_008ED5C0 __asm__("data_008ED5C0");
extern Data_008ED5CB data_008ED5CB __asm__("data_008ED5CB");
extern Data_008EDE00 data_008EDE00 __asm__("data_008EDE00");
extern Data_008EDE1C data_008EDE1C __asm__("data_008EDE1C");
extern Data_008EDE38 data_008EDE38 __asm__("data_008EDE38");
extern uint32_t data_008EDEA0 __asm__("data_008EDEA0");
extern float data_008EDEA4 __asm__("data_008EDEA4");
extern Data_008EDEA8 data_008EDEA8 __asm__("data_008EDEA8");
extern uint32_t data_008EDED8 __asm__("data_008EDED8");
extern uint32_t data_008EDEDC __asm__("data_008EDEDC");
extern Data_008EDF1C data_008EDF1C __asm__("data_008EDF1C");
extern Data_008EE000 data_008EE000 __asm__("data_008EE000");
extern Data_008EE02C data_008EE02C __asm__("data_008EE02C");
extern uint32_t data_008EE120 __asm__("data_008EE120");
extern uint32_t data_008EE124 __asm__("data_008EE124");
extern Data_008EE128 data_008EE128 __asm__("data_008EE128");
extern Data_008EE168 data_008EE168 __asm__("data_008EE168");
extern Data_008EE1B0 data_008EE1B0 __asm__("data_008EE1B0");
extern Data_008EE230 data_008EE230 __asm__("data_008EE230");
extern Data_008EE244 data_008EE244 __asm__("data_008EE244");
extern float data_008EE260 __asm__("data_008EE260");
extern float data_008EE264 __asm__("data_008EE264");
extern Data_008EE268 data_008EE268 __asm__("data_008EE268");
extern float data_008EE2B0 __asm__("data_008EE2B0");
extern float data_008EE2B4 __asm__("data_008EE2B4");
extern Data_008EE2B8 data_008EE2B8 __asm__("data_008EE2B8");
extern uint32_t data_008EE2C0 __asm__("data_008EE2C0");
extern uint32_t data_008EE2C4 __asm__("data_008EE2C4");
extern Data_008EE2C8 data_008EE2C8 __asm__("data_008EE2C8");
extern float data_008EE310 __asm__("data_008EE310");
extern float data_008EE314 __asm__("data_008EE314");
extern Data_008EE318 data_008EE318 __asm__("data_008EE318");
extern NfsPtr data_008EE3A0 __asm__("data_008EE3A0");
extern Data_008EE4B4 data_008EE4B4 __asm__("data_008EE4B4");
extern float data_008F8370 __asm__("data_008F8370");
extern float data_008F8374 __asm__("data_008F8374");
extern Data_008F8378 data_008F8378 __asm__("data_008F8378");
extern uint32_t data_008F86F4 __asm__("data_008F86F4");
extern uint8_t bss_00911038 __asm__("bss_00911038");
extern uint8_t bss_00911039 __asm__("bss_00911039");
extern Bss_0091103A bss_0091103A __asm__("bss_0091103A");
extern uint32_t bss_00911058 __asm__("bss_00911058");
extern uint32_t bss_0091105C __asm__("bss_0091105C");
extern Bss_00911060 bss_00911060 __asm__("bss_00911060");
extern uint8_t bss_00911092 __asm__("bss_00911092");
extern uint8_t bss_00911093 __asm__("bss_00911093");
extern Bss_00911094 bss_00911094 __asm__("bss_00911094");
extern Bss_009110B0 bss_009110B0 __asm__("bss_009110B0");
extern float bss_009110C0 __asm__("bss_009110C0");
extern uint32_t bss_009110C4 __asm__("bss_009110C4");
extern Bss_009110C8 bss_009110C8 __asm__("bss_009110C8");
extern float bss_009110D0 __asm__("bss_009110D0");
extern uint32_t bss_009110D4 __asm__("bss_009110D4");
extern Bss_009110D8 bss_009110D8 __asm__("bss_009110D8");
extern float bss_009110E0 __asm__("bss_009110E0");
extern float bss_009110E4 __asm__("bss_009110E4");
extern Bss_009110E8 bss_009110E8 __asm__("bss_009110E8");
extern float bss_009110F0 __asm__("bss_009110F0");
extern float bss_009110F4 __asm__("bss_009110F4");
extern Bss_009110F8 bss_009110F8 __asm__("bss_009110F8");
extern uint32_t bss_0091112C __asm__("bss_0091112C");
extern float bss_009111E0 __asm__("bss_009111E0");
extern uint32_t bss_009111E4 __asm__("bss_009111E4");
extern Bss_009111EC bss_009111EC __asm__("bss_009111EC");
extern NfsPtr bss_009111FC __asm__("bss_009111FC");
extern Bss_00911200 bss_00911200 __asm__("bss_00911200");
extern uint32_t bss_00911210 __asm__("bss_00911210");
extern uint32_t bss_00911238 __asm__("bss_00911238");
extern uint32_t bss_0091123C __asm__("bss_0091123C");
extern uint32_t bss_00911240 __asm__("bss_00911240");
extern uint32_t bss_00911244 __asm__("bss_00911244");
extern uint32_t bss_00911250 __asm__("bss_00911250");
extern uint32_t bss_00911254 __asm__("bss_00911254");
extern uint32_t bss_00911258 __asm__("bss_00911258");
extern uint32_t bss_0091125C __asm__("bss_0091125C");
extern uint32_t bss_00911288 __asm__("bss_00911288");
extern uint32_t bss_0091128C __asm__("bss_0091128C");
extern uint32_t bss_00911290 __asm__("bss_00911290");
extern uint32_t bss_00911294 __asm__("bss_00911294");
extern uint32_t bss_009112A0 __asm__("bss_009112A0");
extern uint32_t bss_009112A4 __asm__("bss_009112A4");
extern uint32_t bss_009112A8 __asm__("bss_009112A8");
extern uint32_t bss_009112AC __asm__("bss_009112AC");
extern uint32_t bss_009112B8 __asm__("bss_009112B8");
extern uint32_t bss_009112BC __asm__("bss_009112BC");
extern uint32_t bss_009112C0 __asm__("bss_009112C0");
extern uint32_t bss_009112C4 __asm__("bss_009112C4");
extern uint32_t bss_009112D0 __asm__("bss_009112D0");
extern uint32_t bss_009112D4 __asm__("bss_009112D4");
extern uint32_t bss_009112D8 __asm__("bss_009112D8");
extern uint32_t bss_009112DC __asm__("bss_009112DC");
extern uint32_t bss_009112E8 __asm__("bss_009112E8");
extern uint32_t bss_009112EC __asm__("bss_009112EC");
extern uint32_t bss_009112F0 __asm__("bss_009112F0");
extern uint32_t bss_009112F4 __asm__("bss_009112F4");
extern uint32_t bss_009B0890 __asm__("bss_009B0890");

// The same objects as bytes, for NFS_AT: an address of the object and
// nothing said of its type, as the address was before it had a name.
// A file names an object one way or the other, never both: two
// declarations of one symbol are two objects to GCC.
namespace raw {
extern unsigned char cameraDriveBlendTime[] __asm__("cameraDriveBlendTime");
extern unsigned char rdata_008945B4[] __asm__("rdata_008945B4");
extern unsigned char rdata_008945C8[] __asm__("rdata_008945C8");
extern unsigned char rdata_008945E6[] __asm__("rdata_008945E6");
extern unsigned char rdata_00894604[] __asm__("rdata_00894604");
extern unsigned char rdata_0089460C[] __asm__("rdata_0089460C");
extern unsigned char rdata_00894610[] __asm__("rdata_00894610");
extern unsigned char rdata_00894648[] __asm__("rdata_00894648");
extern unsigned char rdata_00894658[] __asm__("rdata_00894658");
extern unsigned char rdata_00894660[] __asm__("rdata_00894660");
extern unsigned char rdata_008946A4[] __asm__("rdata_008946A4");
extern unsigned char rdata_008946DC[] __asm__("rdata_008946DC");
extern unsigned char rdata_008946EB[] __asm__("rdata_008946EB");
extern unsigned char rdata_00894714[] __asm__("rdata_00894714");
extern unsigned char rdata_00894727[] __asm__("rdata_00894727");
extern unsigned char rdata_00894737[] __asm__("rdata_00894737");
extern unsigned char rdata_0089474C[] __asm__("rdata_0089474C");
extern unsigned char rdata_00894758[] __asm__("rdata_00894758");
extern unsigned char rdata_00894764[] __asm__("rdata_00894764");
extern unsigned char rdata_00894780[] __asm__("rdata_00894780");
extern unsigned char rdata_008947B0[] __asm__("rdata_008947B0");
extern unsigned char rdata_008947C0[] __asm__("rdata_008947C0");
extern unsigned char rdata_008947C4[] __asm__("rdata_008947C4");
extern unsigned char rdata_008947CA[] __asm__("rdata_008947CA");
extern unsigned char rdata_008947EC[] __asm__("rdata_008947EC");
extern unsigned char rdata_008947F0[] __asm__("rdata_008947F0");
extern unsigned char rdata_008947F4[] __asm__("rdata_008947F4");
extern unsigned char rdata_008947F8[] __asm__("rdata_008947F8");
extern unsigned char rdata_008947FC[] __asm__("rdata_008947FC");
extern unsigned char rdata_0089490C[] __asm__("rdata_0089490C");
extern unsigned char rdata_00894920[] __asm__("rdata_00894920");
extern unsigned char rdata_00894930[] __asm__("rdata_00894930");
extern unsigned char rdata_00894B6C[] __asm__("rdata_00894B6C");
extern unsigned char rdata_00894C18[] __asm__("rdata_00894C18");
extern unsigned char rdata_00894C70[] __asm__("rdata_00894C70");
extern unsigned char rdata_00894CC8[] __asm__("rdata_00894CC8");
extern unsigned char rdata_00894D60[] __asm__("rdata_00894D60");
extern unsigned char rdata_00894DF0[] __asm__("rdata_00894DF0");
extern unsigned char rdata_00894EDC[] __asm__("rdata_00894EDC");
extern unsigned char rdata_00894EE0[] __asm__("rdata_00894EE0");
extern unsigned char rdata_00894FC0[] __asm__("rdata_00894FC0");
extern unsigned char rdata_00894FC8[] __asm__("rdata_00894FC8");
extern unsigned char rdata_00894FD4[] __asm__("rdata_00894FD4");
extern unsigned char rdata_00894FE0[] __asm__("rdata_00894FE0");
extern unsigned char rdata_00894FFC[] __asm__("rdata_00894FFC");
extern unsigned char rdata_00895010[] __asm__("rdata_00895010");
extern unsigned char rdata_00895014[] __asm__("rdata_00895014");
extern unsigned char rdata_00895028[] __asm__("rdata_00895028");
extern unsigned char rdata_00895078[] __asm__("rdata_00895078");
extern unsigned char rdata_008950C0[] __asm__("rdata_008950C0");
extern unsigned char rdata_00895104[] __asm__("rdata_00895104");
extern unsigned char rdata_00895238[] __asm__("rdata_00895238");
extern unsigned char rdata_00895264[] __asm__("rdata_00895264");
extern unsigned char rdata_00895288[] __asm__("rdata_00895288");
extern unsigned char rdata_00895290[] __asm__("rdata_00895290");
extern unsigned char rdata_00895294[] __asm__("rdata_00895294");
extern unsigned char data_008ED5C0[] __asm__("data_008ED5C0");
extern unsigned char data_008ED5CB[] __asm__("data_008ED5CB");
extern unsigned char data_008EDE00[] __asm__("data_008EDE00");
extern unsigned char data_008EDE1C[] __asm__("data_008EDE1C");
extern unsigned char data_008EDE38[] __asm__("data_008EDE38");
extern unsigned char data_008EDEA0[] __asm__("data_008EDEA0");
extern unsigned char data_008EDEA4[] __asm__("data_008EDEA4");
extern unsigned char data_008EDEA8[] __asm__("data_008EDEA8");
extern unsigned char data_008EDED8[] __asm__("data_008EDED8");
extern unsigned char data_008EDEDC[] __asm__("data_008EDEDC");
extern unsigned char data_008EDF1C[] __asm__("data_008EDF1C");
extern unsigned char data_008EE000[] __asm__("data_008EE000");
extern unsigned char data_008EE02C[] __asm__("data_008EE02C");
extern unsigned char data_008EE120[] __asm__("data_008EE120");
extern unsigned char data_008EE124[] __asm__("data_008EE124");
extern unsigned char data_008EE128[] __asm__("data_008EE128");
extern unsigned char data_008EE168[] __asm__("data_008EE168");
extern unsigned char data_008EE1B0[] __asm__("data_008EE1B0");
extern unsigned char data_008EE230[] __asm__("data_008EE230");
extern unsigned char data_008EE244[] __asm__("data_008EE244");
extern unsigned char data_008EE260[] __asm__("data_008EE260");
extern unsigned char data_008EE264[] __asm__("data_008EE264");
extern unsigned char data_008EE268[] __asm__("data_008EE268");
extern unsigned char data_008EE2B0[] __asm__("data_008EE2B0");
extern unsigned char data_008EE2B4[] __asm__("data_008EE2B4");
extern unsigned char data_008EE2B8[] __asm__("data_008EE2B8");
extern unsigned char data_008EE2C0[] __asm__("data_008EE2C0");
extern unsigned char data_008EE2C4[] __asm__("data_008EE2C4");
extern unsigned char data_008EE2C8[] __asm__("data_008EE2C8");
extern unsigned char data_008EE310[] __asm__("data_008EE310");
extern unsigned char data_008EE314[] __asm__("data_008EE314");
extern unsigned char data_008EE318[] __asm__("data_008EE318");
extern unsigned char data_008EE3A0[] __asm__("data_008EE3A0");
extern unsigned char data_008EE4B4[] __asm__("data_008EE4B4");
extern unsigned char data_008F8370[] __asm__("data_008F8370");
extern unsigned char data_008F8374[] __asm__("data_008F8374");
extern unsigned char data_008F8378[] __asm__("data_008F8378");
extern unsigned char data_008F86F4[] __asm__("data_008F86F4");
extern unsigned char bss_00911038[] __asm__("bss_00911038");
extern unsigned char bss_00911039[] __asm__("bss_00911039");
extern unsigned char bss_0091103A[] __asm__("bss_0091103A");
extern unsigned char bss_00911058[] __asm__("bss_00911058");
extern unsigned char bss_0091105C[] __asm__("bss_0091105C");
extern unsigned char bss_00911060[] __asm__("bss_00911060");
extern unsigned char bss_00911092[] __asm__("bss_00911092");
extern unsigned char bss_00911093[] __asm__("bss_00911093");
extern unsigned char bss_00911094[] __asm__("bss_00911094");
extern unsigned char bss_009110B0[] __asm__("bss_009110B0");
extern unsigned char bss_009110C0[] __asm__("bss_009110C0");
extern unsigned char bss_009110C4[] __asm__("bss_009110C4");
extern unsigned char bss_009110C8[] __asm__("bss_009110C8");
extern unsigned char bss_009110D0[] __asm__("bss_009110D0");
extern unsigned char bss_009110D4[] __asm__("bss_009110D4");
extern unsigned char bss_009110D8[] __asm__("bss_009110D8");
extern unsigned char bss_009110E0[] __asm__("bss_009110E0");
extern unsigned char bss_009110E4[] __asm__("bss_009110E4");
extern unsigned char bss_009110E8[] __asm__("bss_009110E8");
extern unsigned char bss_009110F0[] __asm__("bss_009110F0");
extern unsigned char bss_009110F4[] __asm__("bss_009110F4");
extern unsigned char bss_009110F8[] __asm__("bss_009110F8");
extern unsigned char bss_0091112C[] __asm__("bss_0091112C");
extern unsigned char bss_009111E0[] __asm__("bss_009111E0");
extern unsigned char bss_009111E4[] __asm__("bss_009111E4");
extern unsigned char bss_009111EC[] __asm__("bss_009111EC");
extern unsigned char bss_009111FC[] __asm__("bss_009111FC");
extern unsigned char bss_00911200[] __asm__("bss_00911200");
extern unsigned char bss_00911210[] __asm__("bss_00911210");
extern unsigned char bss_00911238[] __asm__("bss_00911238");
extern unsigned char bss_0091123C[] __asm__("bss_0091123C");
extern unsigned char bss_00911240[] __asm__("bss_00911240");
extern unsigned char bss_00911244[] __asm__("bss_00911244");
extern unsigned char bss_00911250[] __asm__("bss_00911250");
extern unsigned char bss_00911254[] __asm__("bss_00911254");
extern unsigned char bss_00911258[] __asm__("bss_00911258");
extern unsigned char bss_0091125C[] __asm__("bss_0091125C");
extern unsigned char bss_00911288[] __asm__("bss_00911288");
extern unsigned char bss_0091128C[] __asm__("bss_0091128C");
extern unsigned char bss_00911290[] __asm__("bss_00911290");
extern unsigned char bss_00911294[] __asm__("bss_00911294");
extern unsigned char bss_009112A0[] __asm__("bss_009112A0");
extern unsigned char bss_009112A4[] __asm__("bss_009112A4");
extern unsigned char bss_009112A8[] __asm__("bss_009112A8");
extern unsigned char bss_009112AC[] __asm__("bss_009112AC");
extern unsigned char bss_009112B8[] __asm__("bss_009112B8");
extern unsigned char bss_009112BC[] __asm__("bss_009112BC");
extern unsigned char bss_009112C0[] __asm__("bss_009112C0");
extern unsigned char bss_009112C4[] __asm__("bss_009112C4");
extern unsigned char bss_009112D0[] __asm__("bss_009112D0");
extern unsigned char bss_009112D4[] __asm__("bss_009112D4");
extern unsigned char bss_009112D8[] __asm__("bss_009112D8");
extern unsigned char bss_009112DC[] __asm__("bss_009112DC");
extern unsigned char bss_009112E8[] __asm__("bss_009112E8");
extern unsigned char bss_009112EC[] __asm__("bss_009112EC");
extern unsigned char bss_009112F0[] __asm__("bss_009112F0");
extern unsigned char bss_009112F4[] __asm__("bss_009112F4");
extern unsigned char bss_009B0890[] __asm__("bss_009B0890");
}  // namespace raw

// The original's address of each label: the label is the address.
namespace at {
inline constexpr unsigned cameraDriveBlendTime = 0x008ED454u;
inline constexpr unsigned rdata_008945B4 = 0x008945B4u;
inline constexpr unsigned rdata_008945C8 = 0x008945C8u;
inline constexpr unsigned rdata_008945E6 = 0x008945E6u;
inline constexpr unsigned rdata_00894604 = 0x00894604u;
inline constexpr unsigned rdata_0089460C = 0x0089460Cu;
inline constexpr unsigned rdata_00894610 = 0x00894610u;
inline constexpr unsigned rdata_00894648 = 0x00894648u;
inline constexpr unsigned rdata_00894658 = 0x00894658u;
inline constexpr unsigned rdata_00894660 = 0x00894660u;
inline constexpr unsigned rdata_008946A4 = 0x008946A4u;
inline constexpr unsigned rdata_008946DC = 0x008946DCu;
inline constexpr unsigned rdata_008946EB = 0x008946EBu;
inline constexpr unsigned rdata_00894714 = 0x00894714u;
inline constexpr unsigned rdata_00894727 = 0x00894727u;
inline constexpr unsigned rdata_00894737 = 0x00894737u;
inline constexpr unsigned rdata_0089474C = 0x0089474Cu;
inline constexpr unsigned rdata_00894758 = 0x00894758u;
inline constexpr unsigned rdata_00894764 = 0x00894764u;
inline constexpr unsigned rdata_00894780 = 0x00894780u;
inline constexpr unsigned rdata_008947B0 = 0x008947B0u;
inline constexpr unsigned rdata_008947C0 = 0x008947C0u;
inline constexpr unsigned rdata_008947C4 = 0x008947C4u;
inline constexpr unsigned rdata_008947CA = 0x008947CAu;
inline constexpr unsigned rdata_008947EC = 0x008947ECu;
inline constexpr unsigned rdata_008947F0 = 0x008947F0u;
inline constexpr unsigned rdata_008947F4 = 0x008947F4u;
inline constexpr unsigned rdata_008947F8 = 0x008947F8u;
inline constexpr unsigned rdata_008947FC = 0x008947FCu;
inline constexpr unsigned rdata_0089490C = 0x0089490Cu;
inline constexpr unsigned rdata_00894920 = 0x00894920u;
inline constexpr unsigned rdata_00894930 = 0x00894930u;
inline constexpr unsigned rdata_00894B6C = 0x00894B6Cu;
inline constexpr unsigned rdata_00894C18 = 0x00894C18u;
inline constexpr unsigned rdata_00894C70 = 0x00894C70u;
inline constexpr unsigned rdata_00894CC8 = 0x00894CC8u;
inline constexpr unsigned rdata_00894D60 = 0x00894D60u;
inline constexpr unsigned rdata_00894DF0 = 0x00894DF0u;
inline constexpr unsigned rdata_00894EDC = 0x00894EDCu;
inline constexpr unsigned rdata_00894EE0 = 0x00894EE0u;
inline constexpr unsigned rdata_00894FC0 = 0x00894FC0u;
inline constexpr unsigned rdata_00894FC8 = 0x00894FC8u;
inline constexpr unsigned rdata_00894FD4 = 0x00894FD4u;
inline constexpr unsigned rdata_00894FE0 = 0x00894FE0u;
inline constexpr unsigned rdata_00894FFC = 0x00894FFCu;
inline constexpr unsigned rdata_00895010 = 0x00895010u;
inline constexpr unsigned rdata_00895014 = 0x00895014u;
inline constexpr unsigned rdata_00895028 = 0x00895028u;
inline constexpr unsigned rdata_00895078 = 0x00895078u;
inline constexpr unsigned rdata_008950C0 = 0x008950C0u;
inline constexpr unsigned rdata_00895104 = 0x00895104u;
inline constexpr unsigned rdata_00895238 = 0x00895238u;
inline constexpr unsigned rdata_00895264 = 0x00895264u;
inline constexpr unsigned rdata_00895288 = 0x00895288u;
inline constexpr unsigned rdata_00895290 = 0x00895290u;
inline constexpr unsigned rdata_00895294 = 0x00895294u;
inline constexpr unsigned data_008ED5C0 = 0x008ED5C0u;
inline constexpr unsigned data_008ED5CB = 0x008ED5CBu;
inline constexpr unsigned data_008EDE00 = 0x008EDE00u;
inline constexpr unsigned data_008EDE1C = 0x008EDE1Cu;
inline constexpr unsigned data_008EDE38 = 0x008EDE38u;
inline constexpr unsigned data_008EDEA0 = 0x008EDEA0u;
inline constexpr unsigned data_008EDEA4 = 0x008EDEA4u;
inline constexpr unsigned data_008EDEA8 = 0x008EDEA8u;
inline constexpr unsigned data_008EDED8 = 0x008EDED8u;
inline constexpr unsigned data_008EDEDC = 0x008EDEDCu;
inline constexpr unsigned data_008EDF1C = 0x008EDF1Cu;
inline constexpr unsigned data_008EE000 = 0x008EE000u;
inline constexpr unsigned data_008EE02C = 0x008EE02Cu;
inline constexpr unsigned data_008EE120 = 0x008EE120u;
inline constexpr unsigned data_008EE124 = 0x008EE124u;
inline constexpr unsigned data_008EE128 = 0x008EE128u;
inline constexpr unsigned data_008EE168 = 0x008EE168u;
inline constexpr unsigned data_008EE1B0 = 0x008EE1B0u;
inline constexpr unsigned data_008EE230 = 0x008EE230u;
inline constexpr unsigned data_008EE244 = 0x008EE244u;
inline constexpr unsigned data_008EE260 = 0x008EE260u;
inline constexpr unsigned data_008EE264 = 0x008EE264u;
inline constexpr unsigned data_008EE268 = 0x008EE268u;
inline constexpr unsigned data_008EE2B0 = 0x008EE2B0u;
inline constexpr unsigned data_008EE2B4 = 0x008EE2B4u;
inline constexpr unsigned data_008EE2B8 = 0x008EE2B8u;
inline constexpr unsigned data_008EE2C0 = 0x008EE2C0u;
inline constexpr unsigned data_008EE2C4 = 0x008EE2C4u;
inline constexpr unsigned data_008EE2C8 = 0x008EE2C8u;
inline constexpr unsigned data_008EE310 = 0x008EE310u;
inline constexpr unsigned data_008EE314 = 0x008EE314u;
inline constexpr unsigned data_008EE318 = 0x008EE318u;
inline constexpr unsigned data_008EE3A0 = 0x008EE3A0u;
inline constexpr unsigned data_008EE4B4 = 0x008EE4B4u;
inline constexpr unsigned data_008F8370 = 0x008F8370u;
inline constexpr unsigned data_008F8374 = 0x008F8374u;
inline constexpr unsigned data_008F8378 = 0x008F8378u;
inline constexpr unsigned data_008F86F4 = 0x008F86F4u;
inline constexpr unsigned bss_00911038 = 0x00911038u;
inline constexpr unsigned bss_00911039 = 0x00911039u;
inline constexpr unsigned bss_0091103A = 0x0091103Au;
inline constexpr unsigned bss_00911058 = 0x00911058u;
inline constexpr unsigned bss_0091105C = 0x0091105Cu;
inline constexpr unsigned bss_00911060 = 0x00911060u;
inline constexpr unsigned bss_00911092 = 0x00911092u;
inline constexpr unsigned bss_00911093 = 0x00911093u;
inline constexpr unsigned bss_00911094 = 0x00911094u;
inline constexpr unsigned bss_009110B0 = 0x009110B0u;
inline constexpr unsigned bss_009110C0 = 0x009110C0u;
inline constexpr unsigned bss_009110C4 = 0x009110C4u;
inline constexpr unsigned bss_009110C8 = 0x009110C8u;
inline constexpr unsigned bss_009110D0 = 0x009110D0u;
inline constexpr unsigned bss_009110D4 = 0x009110D4u;
inline constexpr unsigned bss_009110D8 = 0x009110D8u;
inline constexpr unsigned bss_009110E0 = 0x009110E0u;
inline constexpr unsigned bss_009110E4 = 0x009110E4u;
inline constexpr unsigned bss_009110E8 = 0x009110E8u;
inline constexpr unsigned bss_009110F0 = 0x009110F0u;
inline constexpr unsigned bss_009110F4 = 0x009110F4u;
inline constexpr unsigned bss_009110F8 = 0x009110F8u;
inline constexpr unsigned bss_0091112C = 0x0091112Cu;
inline constexpr unsigned bss_009111E0 = 0x009111E0u;
inline constexpr unsigned bss_009111E4 = 0x009111E4u;
inline constexpr unsigned bss_009111EC = 0x009111ECu;
inline constexpr unsigned bss_009111FC = 0x009111FCu;
inline constexpr unsigned bss_00911200 = 0x00911200u;
inline constexpr unsigned bss_00911210 = 0x00911210u;
inline constexpr unsigned bss_00911238 = 0x00911238u;
inline constexpr unsigned bss_0091123C = 0x0091123Cu;
inline constexpr unsigned bss_00911240 = 0x00911240u;
inline constexpr unsigned bss_00911244 = 0x00911244u;
inline constexpr unsigned bss_00911250 = 0x00911250u;
inline constexpr unsigned bss_00911254 = 0x00911254u;
inline constexpr unsigned bss_00911258 = 0x00911258u;
inline constexpr unsigned bss_0091125C = 0x0091125Cu;
inline constexpr unsigned bss_00911288 = 0x00911288u;
inline constexpr unsigned bss_0091128C = 0x0091128Cu;
inline constexpr unsigned bss_00911290 = 0x00911290u;
inline constexpr unsigned bss_00911294 = 0x00911294u;
inline constexpr unsigned bss_009112A0 = 0x009112A0u;
inline constexpr unsigned bss_009112A4 = 0x009112A4u;
inline constexpr unsigned bss_009112A8 = 0x009112A8u;
inline constexpr unsigned bss_009112AC = 0x009112ACu;
inline constexpr unsigned bss_009112B8 = 0x009112B8u;
inline constexpr unsigned bss_009112BC = 0x009112BCu;
inline constexpr unsigned bss_009112C0 = 0x009112C0u;
inline constexpr unsigned bss_009112C4 = 0x009112C4u;
inline constexpr unsigned bss_009112D0 = 0x009112D0u;
inline constexpr unsigned bss_009112D4 = 0x009112D4u;
inline constexpr unsigned bss_009112D8 = 0x009112D8u;
inline constexpr unsigned bss_009112DC = 0x009112DCu;
inline constexpr unsigned bss_009112E8 = 0x009112E8u;
inline constexpr unsigned bss_009112EC = 0x009112ECu;
inline constexpr unsigned bss_009112F0 = 0x009112F0u;
inline constexpr unsigned bss_009112F4 = 0x009112F4u;
inline constexpr unsigned bss_009B0890 = 0x009B0890u;
}  // namespace at

}  // namespace nfs::copy
