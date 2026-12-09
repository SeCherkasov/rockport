// The objects of the copy of the original's data owned by `ai`, by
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
struct __attribute__((packed)) PursuitFormationReachScaleRecord {
    float value;
    uint32_t unk_04[6];
};
static_assert(sizeof(PursuitFormationReachScaleRecord) == 0x1c);
static_assert(offsetof(PursuitFormationReachScaleRecord, value) == 0);
extern NFS_COPY_READONLY PursuitFormationReachScaleRecord pursuitFormationReachScale __asm__("pursuitFormationReachScale");

struct __attribute__((packed)) AiOneFifthRecord {
    float value;
    uint32_t unk_04[7];
};
static_assert(sizeof(AiOneFifthRecord) == 0x20);
static_assert(offsetof(AiOneFifthRecord, value) == 0);
extern NFS_COPY_READONLY AiOneFifthRecord aiOneFifth __asm__("aiOneFifth");

struct __attribute__((packed)) AiPursuitSevenRecord {
    float value;
    uint32_t unk_04[2];
};
static_assert(sizeof(AiPursuitSevenRecord) == 0xc);
static_assert(offsetof(AiPursuitSevenRecord, value) == 0);
extern NFS_COPY_READONLY AiPursuitSevenRecord aiPursuitSeven __asm__("aiPursuitSeven");

struct __attribute__((packed)) Bss_009203AC {
    uint8_t unk_00;
    uint8_t unk_01[3];
};
struct __attribute__((packed)) Data_008EB290 {
    uint32_t unk_00;
    uint32_t unk_04[30];
};
struct __attribute__((packed)) Data_008EB30C {
    float field_00;
    uint32_t unk_04[2];
};
struct __attribute__((packed)) Data_008EB318 {
    float field_00;
    uint32_t unk_04[8];
};
struct __attribute__((packed)) Data_008EB3A8 {
    uint32_t unk_00;
    float field_04;
    uint32_t unk_08;
    float field_0C;
    NfsPtr field_10;
};
struct __attribute__((packed)) Data_008EB40C {
    uint32_t unk_00;
    float field_04;
    uint32_t unk_08;
    float field_0C;
    NfsPtr field_10;
};
struct __attribute__((packed)) Data_008EB420 {
    uint32_t unk_00;
    float field_04;
    uint32_t unk_08;
    float field_0C;
    NfsPtr field_10;
};
struct __attribute__((packed)) Data_008EB434 {
    uint32_t unk_00;
    float field_04;
    uint32_t unk_08;
    float field_0C;
    NfsPtr field_10;
    uint32_t unk_14;
    float field_18;
    uint32_t unk_1C;
    float field_20;
    NfsPtr field_24;
    uint32_t unk_28[4];
    NfsPtr field_38;
    uint32_t unk_3C[4];
    NfsPtr field_4C;
    uint32_t unk_50[4];
    NfsPtr field_60;
    uint32_t unk_64[4];
    NfsPtr field_74;
    uint32_t unk_78;
    uint32_t unk_7C[3];
    NfsPtr field_88;
};
struct __attribute__((packed)) Data_008EB4C0 {
    uint32_t unk_00;
    float field_04;
    uint32_t unk_08;
    float field_0C;
    NfsPtr field_10;
};
struct __attribute__((packed)) Data_008EB4D4 {
    uint32_t unk_00;
    float field_04;
    uint32_t unk_08;
    float field_0C;
    NfsPtr field_10;
};
struct __attribute__((packed)) Data_008EB4E8 {
    uint32_t unk_00;
    float field_04;
    uint32_t unk_08;
    float field_0C;
    NfsPtr field_10;
};
struct __attribute__((packed)) Data_008EB4FC {
    uint32_t unk_00;
    float field_04;
    uint32_t unk_08;
    float field_0C;
    NfsPtr field_10;
};
struct __attribute__((packed)) Data_008EB5A8 {
    uint32_t unk_00;
    float field_04;
    uint32_t unk_08;
    float field_0C;
    NfsPtr field_10;
};
struct __attribute__((packed)) Data_008EB5BC {
    uint32_t unk_00;
    float field_04;
    uint32_t unk_08;
    float field_0C;
    NfsPtr field_10;
};
struct __attribute__((packed)) Data_008EB5D0 {
    uint32_t unk_00;
    float field_04;
    uint32_t unk_08;
    float field_0C;
    NfsPtr field_10;
    uint32_t unk_14;
};
static_assert(sizeof(Data_008EB5D0) == 0x18);
using Data_008EC0F0 = uint32_t[72];
struct __attribute__((packed)) Data_0090D5F4 {
    uint32_t unk_00;
    uint8_t unk_04[2];
};
struct __attribute__((packed)) Data_0090D5FA {
    uint8_t unk_00;
    uint8_t unk_01[1];
};
struct __attribute__((packed)) Group_0090D5F4 {
    Data_0090D5F4 data_0090D5F4;
    Data_0090D5FA data_0090D5FA;
};
struct __attribute__((packed)) Data_0090D600 {
    float field_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Data_0090D608 {
    uint8_t unk_00;
    uint8_t unk_01[3];
};
struct __attribute__((packed)) Data_0090D611 {
    uint8_t unk_00;
    uint8_t unk_01[2];
};
struct __attribute__((packed)) Group_0090D610 {
    uint8_t data_0090D610;
    Data_0090D611 data_0090D611;
};
struct __attribute__((packed)) Data_0090D61C {
    uint32_t unk_00;
    uint8_t unk_04[1];
};
struct __attribute__((packed)) Data_0090D621 {
    uint8_t field_00;
    uint8_t unk_01[30];
};
struct __attribute__((packed)) Group_0090D61C {
    Data_0090D61C data_0090D61C;
    Data_0090D621 data_0090D621;
};
struct __attribute__((packed)) Data_0090D660 {
    NfsPtr field_00;
    NfsPtr field_04;
    uint32_t unk_08;
    uint32_t field_0C;
    uint8_t unk_10[80];
};
struct __attribute__((packed)) Data_0090D73C {
    uint32_t unk_00;
    NfsPtr field_04;
    uint32_t field_08;
};
struct __attribute__((packed)) Data_0090D9A8 {
    float field_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Rdata_008905FC {
    float field_00;
    uint32_t unk_04;
};
struct __attribute__((packed)) Rdata_00890604 {
    float field_00;
    uint32_t unk_04[3];
};
struct __attribute__((packed)) Rdata_00890614 {
    float field_00;
    uint32_t unk_04[3];
};
struct __attribute__((packed)) Rdata_00890624 {
    float field_00;
    uint32_t unk_04;
};
struct __attribute__((packed)) Rdata_0089062C {
    float field_00;
    uint32_t unk_04;
};
struct __attribute__((packed)) Rdata_0089064C {
    float field_00;
    uint32_t unk_04[2];
};
struct __attribute__((packed)) Rdata_00890658 {
    float field_00;
    uint32_t unk_04[14];
};
struct __attribute__((packed)) Rdata_00890694 {
    float field_00;
    uint32_t unk_04[2];
};
struct __attribute__((packed)) Rdata_008906A0 {
    float field_00;
    uint32_t unk_04[10];
};
struct __attribute__((packed)) Rdata_008906CC {
    float field_00;
    uint32_t unk_04[3];
    uint8_t unk_10[8];
    uint32_t unk_18[16];
};
using Rdata_00890724 = uint32_t[3];
using Rdata_00890730 = uint32_t[54];
struct __attribute__((packed)) Rdata_00890808 {
    float field_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Rdata_00890810 {
    float field_00;
    uint32_t unk_04[11];
};
struct __attribute__((packed)) Rdata_00890840 {
    float field_00;
    uint32_t unk_04[5];
};
struct __attribute__((packed)) Rdata_00890884 {
    float field_00;
    uint32_t unk_04[8];
};
struct __attribute__((packed)) Rdata_008908A8 {
    float field_00;
    uint32_t unk_04[4];
};
struct __attribute__((packed)) Rdata_008908BC {
    float field_00;
    uint32_t unk_04[10];
};
struct __attribute__((packed)) Rdata_00890904 {
    char field_00[22];
    uint8_t unk_16[2];
};
using Rdata_0089091C = char[16];
struct __attribute__((packed)) Rdata_0089092C {
    char field_00[14];
    uint8_t unk_0E[2];
    uint32_t unk_10[7];
};
struct __attribute__((packed)) Rdata_0089098C {
    float field_00;
    NfsCodePtr field_04[148];
};
using Rdata_00890CDC = NfsCodePtr[17];
struct __attribute__((packed)) Rdata_00890D68 {
    float field_00;
    char field_04[11];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_00890DE8 {
    float field_00;
    NfsCodePtr field_04[4];
};
using Rdata_00890E28 = float[12];
using Rdata_00890F94 = NfsCodePtr[11];
struct __attribute__((packed)) Rdata_00890FD4 {
    char field_00[21];
    uint8_t field_15;
    uint8_t field_16;
    uint8_t field_17;
};
struct __attribute__((packed)) Rdata_00890FEC {
    char field_00[18];
    uint8_t field_12;
    uint8_t field_13;
};
using Rdata_00891000 = NfsCodePtr[13];
using Rdata_00891088 = NfsCodePtr[12];
struct __attribute__((packed)) Rdata_008910FC {
    float field_00;
    NfsCodePtr field_04;
};
struct __attribute__((packed)) Rdata_0089113C {
    char field_00[17];
    uint8_t field_11;
    uint8_t field_12;
    uint8_t field_13;
};
using Rdata_00891150 = char[16];
struct __attribute__((packed)) Rdata_00891160 {
    char field_00[18];
    uint8_t unk_12[2];
};
struct __attribute__((packed)) Rdata_00891174 {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_008911B4 {
    char field_00[21];
    uint8_t unk_15[3];
};
using Rdata_008911CC = NfsCodePtr[16];
using Rdata_0089125C = NfsCodePtr[34];
using Rdata_00891304 = NfsCodePtr[12];
using Rdata_0089134C = NfsCodePtr[37];
using Rdata_008913E4 = NfsCodePtr[79];
using Rdata_00891524 = char[12];
struct __attribute__((packed)) Rdata_00891530 {
    char field_00[14];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_00891540 {
    char field_00[13];
    uint8_t unk_0D[3];
};
using Rdata_00891550 = char[20];
struct __attribute__((packed)) Rdata_008915AC {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_00891624 {
    float field_00;
    char field_04[15];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_00891674 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_00891680 {
    char field_00[17];
    uint8_t field_11;
    uint8_t field_12;
    uint8_t field_13;
};
struct __attribute__((packed)) Rdata_008916B0 {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_008916C4 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_00891990 {
    NfsCodePtr field_00[353];
    uint8_t unk_584[4];
};
using Rdata_0089293C = NfsCodePtr[133];
struct __attribute__((packed)) Rdata_00892BAC {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_00892BC4 {
    char field_00[11];
    uint8_t unk_0B[1];
};
using Rdata_00892BD0 = NfsCodePtr[4];
struct __attribute__((packed)) Rdata_00892BE0 {
    char field_00[13];
    uint8_t unk_0D[3];
};
using Rdata_00892BF0 = NfsCodePtr[4];
struct __attribute__((packed)) Rdata_00892C24 {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_00892C4C {
    char field_00[23];
    uint8_t unk_17[1];
};
using Rdata_00892C64 = NfsCodePtr[4];
struct __attribute__((packed)) Rdata_00892C74 {
    char field_00[18];
    uint8_t unk_12[2];
};
using Rdata_00892C98 = char[12];
struct __attribute__((packed)) Rdata_00892CC4 {
    char field_00[18];
    uint8_t unk_12[2];
};
using Rdata_00892CD8 = NfsCodePtr[4];
using Rdata_00892CE8 = char[24];
struct __attribute__((packed)) Rdata_00892FB0 {
    float field_00;
    uint8_t unk_04[4];
};
using Rdata_00892FD8 = char[16];
struct __attribute__((packed)) Rdata_0089302C {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_0089303C {
    char field_00[15];
    uint8_t unk_0F[1];
};
using Rdata_0089304C = char[16];
struct __attribute__((packed)) Rdata_0089305C {
    char field_00[17];
    uint8_t unk_11[3];
};
using Rdata_00893070 = char[20];
using Rdata_008AAA2C = char[8];
struct __attribute__((packed)) Rdata_008B0668 {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_008BF27C {
    char field_00[16];
    NfsPtr field_10;
    NfsCodePtr field_14[2];
    NfsPtr field_1C;
    NfsCodePtr field_20[2];
};
struct __attribute__((packed)) Rdata_008BF2A4 {
    char field_00[24];
    NfsPtr field_18;
    NfsCodePtr field_1C[2];
    uint32_t unk_24[159];
    uint8_t unk_2A0[2];
};
struct __attribute__((packed)) Rdata_008BF546 {
    char field_00[5];
    uint8_t unk_05[1];
    uint32_t unk_06[2];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_008BF556 {
    char field_00[5];
    uint8_t unk_05[1];
    uint32_t unk_06[74];
    uint8_t unk_12E;
};
struct __attribute__((packed)) Rdata_008BF685 {
    char field_00[6];
    uint8_t unk_06[1];
    uint32_t unk_07[682];
    uint8_t unk_AAF[2];
};
struct __attribute__((packed)) Rdata_008C0136 {
    char field_00[5];
    uint8_t unk_05[1];
    uint32_t unk_06[162];
    uint8_t unk_28E[2];
};
struct __attribute__((packed)) Rdata_008C03C6 {
    char field_00[5];
    uint8_t unk_05[1];
    uint32_t unk_06[4];
    uint32_t unk_16;
    uint32_t unk_1A[3];
    uint32_t unk_26;
    uint32_t unk_2A[3];
    uint32_t unk_36;
    uint32_t unk_3A[3];
    uint32_t unk_46;
    uint32_t unk_4A[3];
    uint32_t unk_56;
    uint32_t unk_5A[3];
    uint32_t unk_66;
    uint32_t unk_6A[3];
    uint32_t unk_76;
    uint32_t unk_7A[3];
    uint32_t unk_86;
    uint32_t unk_8A[3];
    uint32_t unk_96;
    uint32_t unk_9A[3];
    uint32_t unk_A6;
    uint32_t unk_AA[3];
    uint32_t unk_B6;
    uint32_t unk_BA[3];
    uint32_t unk_C6;
    uint32_t unk_CA[5];
    uint8_t unk_DE[2];
};
struct __attribute__((packed)) Rdata_008C04A6 {
    char field_00[5];
    uint8_t unk_05[1];
    uint32_t unk_06[2];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_008C04B6 {
    char field_00[5];
    uint8_t unk_05[1];
    uint32_t unk_06[2];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_008C04C6 {
    char field_00[5];
    uint8_t unk_05[1];
    uint32_t unk_06[2];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_008C04D6 {
    char field_00[5];
    uint8_t unk_05[1];
    uint32_t unk_06[2];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_008C04E6 {
    char field_00[5];
    uint8_t unk_05[1];
    uint32_t unk_06[2];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_008C04F6 {
    char field_00[5];
    uint8_t unk_05[1];
    uint32_t unk_06[2];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_008C0506 {
    char field_00[5];
    uint8_t unk_05[1];
    uint32_t unk_06[2];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_008C0536 {
    char field_00[5];
    uint8_t unk_05[1];
    uint32_t unk_06[2];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_008C05B6 {
    char field_00[5];
    uint8_t unk_05[1];
    uint32_t unk_06[22];
    uint8_t unk_5E[2];
};
struct __attribute__((packed)) Rdata_008C0616 {
    char field_00[5];
    uint8_t unk_05[1];
    uint32_t unk_06[2];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_008C0626 {
    char field_00[5];
    uint8_t unk_05[1];
    uint32_t unk_06[2];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_008C0636 {
    char field_00[5];
    uint8_t unk_05[1];
    uint32_t unk_06[2];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_008C0646 {
    char field_00[5];
    uint8_t unk_05[1];
    uint32_t unk_06[4];
    uint32_t unk_16;
    uint32_t unk_1A[13];
    uint8_t unk_4E[2];
};
struct __attribute__((packed)) Rdata_008C0696 {
    char field_00[5];
    uint8_t unk_05[1];
    uint32_t unk_06[2];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_008C06A6 {
    char field_00[5];
    uint8_t unk_05[1];
    uint32_t unk_06[2];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_008C06B6 {
    char field_00[5];
    uint8_t unk_05[1];
    uint32_t unk_06[2];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_008C06C6 {
    char field_00[5];
    uint8_t unk_05[1];
    uint32_t unk_06[2];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_008C06D6 {
    char field_00[5];
    uint8_t unk_05[1];
    uint32_t unk_06[2];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_008C06E6 {
    char field_00[5];
    uint8_t unk_05[1];
    uint32_t unk_06[2];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_008C06F6 {
    char field_00[5];
    uint8_t unk_05[1];
    uint32_t unk_06[2];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_008C0706 {
    char field_00[5];
    uint8_t unk_05[1];
    uint32_t unk_06[904];
};
struct __attribute__((packed)) Group_008BF2A4 {
    Rdata_008BF2A4 rdata_008BF2A4;
    Rdata_008BF546 rdata_008BF546;
    Rdata_008BF556 rdata_008BF556;
    Rdata_008BF685 rdata_008BF685;
    Rdata_008C0136 rdata_008C0136;
    Rdata_008C03C6 rdata_008C03C6;
    Rdata_008C04A6 rdata_008C04A6;
    Rdata_008C04B6 rdata_008C04B6;
    Rdata_008C04C6 rdata_008C04C6;
    Rdata_008C04D6 rdata_008C04D6;
    Rdata_008C04E6 rdata_008C04E6;
    Rdata_008C04F6 rdata_008C04F6;
    Rdata_008C0506 rdata_008C0506;
    Rdata_008C0536 rdata_008C0536;
    Rdata_008C05B6 rdata_008C05B6;
    Rdata_008C0616 rdata_008C0616;
    Rdata_008C0626 rdata_008C0626;
    Rdata_008C0636 rdata_008C0636;
    Rdata_008C0646 rdata_008C0646;
    Rdata_008C0696 rdata_008C0696;
    Rdata_008C06A6 rdata_008C06A6;
    Rdata_008C06B6 rdata_008C06B6;
    Rdata_008C06C6 rdata_008C06C6;
    Rdata_008C06D6 rdata_008C06D6;
    Rdata_008C06E6 rdata_008C06E6;
    Rdata_008C06F6 rdata_008C06F6;
    Rdata_008C0706 rdata_008C0706;
    uint8_t removed_21F8[12];  // с 0x008C152C: снято 28 байт (removed.txt)
};
struct __attribute__((packed)) Group_008C8BB0 {
    uint8_t removed_00[8];  // с 0x008C8BB0: снято 360 байт (removed.txt)
};
struct __attribute__((packed)) Group_008C9028 {
    uint8_t removed_00[4];  // с 0x008C9028: снято 36 байт (removed.txt)
};
struct __attribute__((packed)) Group_008C904C {
    uint8_t removed_00[4];  // с 0x008C904C: снято 2996 байт (removed.txt)
};
extern NFS_COPY_READONLY Rdata_008905FC rdata_008905FC __asm__("rdata_008905FC");
extern NFS_COPY_READONLY Rdata_00890604 rdata_00890604 __asm__("rdata_00890604");
extern NFS_COPY_READONLY Rdata_00890614 rdata_00890614 __asm__("rdata_00890614");
extern NFS_COPY_READONLY Rdata_00890624 rdata_00890624 __asm__("rdata_00890624");
extern NFS_COPY_READONLY Rdata_0089062C rdata_0089062C __asm__("rdata_0089062C");
extern NFS_COPY_READONLY float rdata_00890648 __asm__("rdata_00890648");
extern NFS_COPY_READONLY Rdata_0089064C rdata_0089064C __asm__("rdata_0089064C");
extern NFS_COPY_READONLY Rdata_00890658 rdata_00890658 __asm__("rdata_00890658");
extern NFS_COPY_READONLY Rdata_00890694 rdata_00890694 __asm__("rdata_00890694");
extern NFS_COPY_READONLY Rdata_008906A0 rdata_008906A0 __asm__("rdata_008906A0");
extern NFS_COPY_READONLY Rdata_008906CC rdata_008906CC __asm__("rdata_008906CC");
extern NFS_COPY_READONLY Rdata_00890724 rdata_00890724 __asm__("rdata_00890724");
extern NFS_COPY_READONLY Rdata_00890730 rdata_00890730 __asm__("rdata_00890730");
extern NFS_COPY_READONLY Rdata_00890808 rdata_00890808 __asm__("rdata_00890808");
extern NFS_COPY_READONLY Rdata_00890810 rdata_00890810 __asm__("rdata_00890810");
extern NFS_COPY_READONLY Rdata_00890840 rdata_00890840 __asm__("rdata_00890840");
extern NFS_COPY_READONLY Rdata_00890884 rdata_00890884 __asm__("rdata_00890884");
extern NFS_COPY_READONLY Rdata_008908A8 rdata_008908A8 __asm__("rdata_008908A8");
extern NFS_COPY_READONLY Rdata_008908BC rdata_008908BC __asm__("rdata_008908BC");
extern NFS_COPY_READONLY Rdata_00890904 rdata_00890904 __asm__("rdata_00890904");
extern NFS_COPY_READONLY Rdata_0089091C rdata_0089091C __asm__("rdata_0089091C");
extern NFS_COPY_READONLY Rdata_0089092C rdata_0089092C __asm__("rdata_0089092C");
extern NFS_COPY_READONLY Rdata_0089098C rdata_0089098C __asm__("rdata_0089098C");
extern NFS_COPY_READONLY float rdata_00890CD8 __asm__("rdata_00890CD8");
extern NFS_COPY_READONLY Rdata_00890CDC rdata_00890CDC __asm__("rdata_00890CDC");
extern NFS_COPY_READONLY float rdata_00890D40 __asm__("rdata_00890D40");
extern NFS_COPY_READONLY float rdata_00890D54 __asm__("rdata_00890D54");
extern NFS_COPY_READONLY float rdata_00890D58 __asm__("rdata_00890D58");
extern NFS_COPY_READONLY float rdata_00890D5C __asm__("rdata_00890D5C");
extern NFS_COPY_READONLY float rdata_00890D64 __asm__("rdata_00890D64");
extern NFS_COPY_READONLY Rdata_00890D68 rdata_00890D68 __asm__("rdata_00890D68");
extern NFS_COPY_READONLY float rdata_00890DB0 __asm__("rdata_00890DB0");
extern NFS_COPY_READONLY float rdata_00890DB4 __asm__("rdata_00890DB4");
extern NFS_COPY_READONLY float rdata_00890DC8 __asm__("rdata_00890DC8");
extern NFS_COPY_READONLY float rdata_00890DD4 __asm__("rdata_00890DD4");
extern NFS_COPY_READONLY Rdata_00890DE8 rdata_00890DE8 __asm__("rdata_00890DE8");
extern NFS_COPY_READONLY float rdata_00890E00 __asm__("rdata_00890E00");
extern NFS_COPY_READONLY float rdata_00890E08 __asm__("rdata_00890E08");
extern NFS_COPY_READONLY Rdata_00890E28 rdata_00890E28 __asm__("rdata_00890E28");
extern NFS_COPY_READONLY NfsDouble rdata_00890EA0 __asm__("rdata_00890EA0");
extern NFS_COPY_READONLY float rdata_00890F8C __asm__("rdata_00890F8C");
extern NFS_COPY_READONLY float rdata_00890F90 __asm__("rdata_00890F90");
extern NFS_COPY_READONLY Rdata_00890F94 rdata_00890F94 __asm__("rdata_00890F94");
extern NFS_COPY_READONLY Rdata_00890FD4 rdata_00890FD4 __asm__("rdata_00890FD4");
extern NFS_COPY_READONLY Rdata_00890FEC rdata_00890FEC __asm__("rdata_00890FEC");
extern NFS_COPY_READONLY Rdata_00891000 rdata_00891000 __asm__("rdata_00891000");
extern NFS_COPY_READONLY float rdata_00891038 __asm__("rdata_00891038");
extern NFS_COPY_READONLY float rdata_0089103C __asm__("rdata_0089103C");
extern NFS_COPY_READONLY float rdata_0089106C __asm__("rdata_0089106C");
extern NFS_COPY_READONLY float rdata_00891070 __asm__("rdata_00891070");
extern NFS_COPY_READONLY float rdata_00891074 __asm__("rdata_00891074");
extern NFS_COPY_READONLY float rdata_00891080 __asm__("rdata_00891080");
extern NFS_COPY_READONLY Rdata_00891088 rdata_00891088 __asm__("rdata_00891088");
extern NFS_COPY_READONLY float rdata_008910B8 __asm__("rdata_008910B8");
extern NFS_COPY_READONLY float rdata_008910C0 __asm__("rdata_008910C0");
extern NFS_COPY_READONLY float rdata_008910C8 __asm__("rdata_008910C8");
extern NFS_COPY_READONLY float rdata_008910D4 __asm__("rdata_008910D4");
extern NFS_COPY_READONLY float rdata_008910D8 __asm__("rdata_008910D8");
extern NFS_COPY_READONLY float rdata_008910E0 __asm__("rdata_008910E0");
extern NFS_COPY_READONLY float rdata_008910E4 __asm__("rdata_008910E4");
extern NFS_COPY_READONLY float rdata_008910F4 __asm__("rdata_008910F4");
extern NFS_COPY_READONLY Rdata_008910FC rdata_008910FC __asm__("rdata_008910FC");
extern NFS_COPY_READONLY float rdata_00891104 __asm__("rdata_00891104");
extern NFS_COPY_READONLY Rdata_0089113C rdata_0089113C __asm__("rdata_0089113C");
extern NFS_COPY_READONLY Rdata_00891150 rdata_00891150 __asm__("rdata_00891150");
extern NFS_COPY_READONLY Rdata_00891160 rdata_00891160 __asm__("rdata_00891160");
extern NFS_COPY_READONLY Rdata_00891174 rdata_00891174 __asm__("rdata_00891174");
extern NFS_COPY_READONLY Rdata_008911B4 rdata_008911B4 __asm__("rdata_008911B4");
extern NFS_COPY_READONLY Rdata_008911CC rdata_008911CC __asm__("rdata_008911CC");
extern NFS_COPY_READONLY Rdata_0089125C rdata_0089125C __asm__("rdata_0089125C");
extern NFS_COPY_READONLY float rdata_00891300 __asm__("rdata_00891300");
extern NFS_COPY_READONLY Rdata_00891304 rdata_00891304 __asm__("rdata_00891304");
extern NFS_COPY_READONLY Rdata_0089134C rdata_0089134C __asm__("rdata_0089134C");
extern NFS_COPY_READONLY Rdata_008913E4 rdata_008913E4 __asm__("rdata_008913E4");
extern NFS_COPY_READONLY float rdata_00891520 __asm__("rdata_00891520");
extern NFS_COPY_READONLY Rdata_00891524 rdata_00891524 __asm__("rdata_00891524");
extern NFS_COPY_READONLY Rdata_00891530 rdata_00891530 __asm__("rdata_00891530");
extern NFS_COPY_READONLY Rdata_00891540 rdata_00891540 __asm__("rdata_00891540");
extern NFS_COPY_READONLY Rdata_00891550 rdata_00891550 __asm__("rdata_00891550");
extern NFS_COPY_READONLY Rdata_008915AC rdata_008915AC __asm__("rdata_008915AC");
extern NFS_COPY_READONLY float rdata_008915F4 __asm__("rdata_008915F4");
extern NFS_COPY_READONLY float rdata_008915F8 __asm__("rdata_008915F8");
extern NFS_COPY_READONLY float rdata_008915FC __asm__("rdata_008915FC");
extern NFS_COPY_READONLY float rdata_00891600 __asm__("rdata_00891600");
extern NFS_COPY_READONLY float rdata_00891604 __asm__("rdata_00891604");
extern NFS_COPY_READONLY float rdata_0089160C __asm__("rdata_0089160C");
extern NFS_COPY_READONLY float rdata_00891610 __asm__("rdata_00891610");
extern NFS_COPY_READONLY float rdata_00891614 __asm__("rdata_00891614");
extern NFS_COPY_READONLY float rdata_00891618 __asm__("rdata_00891618");
extern NFS_COPY_READONLY float rdata_0089161C __asm__("rdata_0089161C");
extern NFS_COPY_READONLY float rdata_00891620 __asm__("rdata_00891620");
extern NFS_COPY_READONLY Rdata_00891624 rdata_00891624 __asm__("rdata_00891624");
extern NFS_COPY_READONLY float rdata_00891638 __asm__("rdata_00891638");
extern NFS_COPY_READONLY float rdata_0089163C __asm__("rdata_0089163C");
extern NFS_COPY_READONLY float rdata_00891640 __asm__("rdata_00891640");
extern NFS_COPY_READONLY float rdata_00891648 __asm__("rdata_00891648");
extern NFS_COPY_READONLY float rdata_00891650 __asm__("rdata_00891650");
extern NFS_COPY_READONLY Rdata_00891674 rdata_00891674 __asm__("rdata_00891674");
extern NFS_COPY_READONLY uint32_t rdata_0089167C __asm__("rdata_0089167C");
extern NFS_COPY_READONLY Rdata_00891680 rdata_00891680 __asm__("rdata_00891680");
extern NFS_COPY_READONLY float rdata_00891694 __asm__("rdata_00891694");
extern NFS_COPY_READONLY Rdata_008916B0 rdata_008916B0 __asm__("rdata_008916B0");
extern NFS_COPY_READONLY Rdata_008916C4 rdata_008916C4 __asm__("rdata_008916C4");
extern NFS_COPY_READONLY float rdata_00891984 __asm__("rdata_00891984");
extern NFS_COPY_READONLY float rdata_0089198C __asm__("rdata_0089198C");
extern NFS_COPY_READONLY Rdata_00891990 rdata_00891990 __asm__("rdata_00891990");
extern NFS_COPY_READONLY Rdata_0089293C rdata_0089293C __asm__("rdata_0089293C");
extern NFS_COPY_READONLY Rdata_00892BAC rdata_00892BAC __asm__("rdata_00892BAC");
extern NFS_COPY_READONLY Rdata_00892BC4 rdata_00892BC4 __asm__("rdata_00892BC4");
extern NFS_COPY_READONLY Rdata_00892BD0 rdata_00892BD0 __asm__("rdata_00892BD0");
extern NFS_COPY_READONLY Rdata_00892BE0 rdata_00892BE0 __asm__("rdata_00892BE0");
extern NFS_COPY_READONLY Rdata_00892BF0 rdata_00892BF0 __asm__("rdata_00892BF0");
extern NFS_COPY_READONLY Rdata_00892C24 rdata_00892C24 __asm__("rdata_00892C24");
extern NFS_COPY_READONLY Rdata_00892C4C rdata_00892C4C __asm__("rdata_00892C4C");
extern NFS_COPY_READONLY Rdata_00892C64 rdata_00892C64 __asm__("rdata_00892C64");
extern NFS_COPY_READONLY Rdata_00892C74 rdata_00892C74 __asm__("rdata_00892C74");
extern NFS_COPY_READONLY Rdata_00892C98 rdata_00892C98 __asm__("rdata_00892C98");
extern NFS_COPY_READONLY Rdata_00892CC4 rdata_00892CC4 __asm__("rdata_00892CC4");
extern NFS_COPY_READONLY Rdata_00892CD8 rdata_00892CD8 __asm__("rdata_00892CD8");
extern NFS_COPY_READONLY Rdata_00892CE8 rdata_00892CE8 __asm__("rdata_00892CE8");
extern NFS_COPY_READONLY Rdata_00892FB0 rdata_00892FB0 __asm__("rdata_00892FB0");
extern NFS_COPY_READONLY NfsDouble rdata_00892FB8 __asm__("rdata_00892FB8");
extern NFS_COPY_READONLY float rdata_00892FC0 __asm__("rdata_00892FC0");
extern NFS_COPY_READONLY Rdata_00892FD8 rdata_00892FD8 __asm__("rdata_00892FD8");
extern NFS_COPY_READONLY Rdata_0089302C rdata_0089302C __asm__("rdata_0089302C");
extern NFS_COPY_READONLY Rdata_0089303C rdata_0089303C __asm__("rdata_0089303C");
extern NFS_COPY_READONLY Rdata_0089304C rdata_0089304C __asm__("rdata_0089304C");
extern NFS_COPY_READONLY Rdata_0089305C rdata_0089305C __asm__("rdata_0089305C");
extern NFS_COPY_READONLY Rdata_00893070 rdata_00893070 __asm__("rdata_00893070");
extern NFS_COPY_READONLY Rdata_008AAA2C rdata_008AAA2C __asm__("rdata_008AAA2C");
extern NFS_COPY_READONLY float rdata_008AFFE0 __asm__("rdata_008AFFE0");
extern NFS_COPY_READONLY float rdata_008AFFE4 __asm__("rdata_008AFFE4");
extern NFS_COPY_READONLY Rdata_008B0668 rdata_008B0668 __asm__("rdata_008B0668");
extern NFS_COPY_READONLY Rdata_008BF27C rdata_008BF27C __asm__("rdata_008BF27C");
extern NFS_COPY_READONLY Rdata_008BF2A4 rdata_008BF2A4 __asm__("rdata_008BF2A4");
extern NFS_COPY_READONLY Rdata_008BF546 rdata_008BF546 __asm__("rdata_008BF546");
extern NFS_COPY_READONLY Rdata_008BF556 rdata_008BF556 __asm__("rdata_008BF556");
extern NFS_COPY_READONLY Rdata_008BF685 rdata_008BF685 __asm__("rdata_008BF685");
extern NFS_COPY_READONLY Rdata_008C0136 rdata_008C0136 __asm__("rdata_008C0136");
extern NFS_COPY_READONLY Rdata_008C03C6 rdata_008C03C6 __asm__("rdata_008C03C6");
extern NFS_COPY_READONLY Rdata_008C04A6 rdata_008C04A6 __asm__("rdata_008C04A6");
extern NFS_COPY_READONLY Rdata_008C04B6 rdata_008C04B6 __asm__("rdata_008C04B6");
extern NFS_COPY_READONLY Rdata_008C04C6 rdata_008C04C6 __asm__("rdata_008C04C6");
extern NFS_COPY_READONLY Rdata_008C04D6 rdata_008C04D6 __asm__("rdata_008C04D6");
extern NFS_COPY_READONLY Rdata_008C04E6 rdata_008C04E6 __asm__("rdata_008C04E6");
extern NFS_COPY_READONLY Rdata_008C04F6 rdata_008C04F6 __asm__("rdata_008C04F6");
extern NFS_COPY_READONLY Rdata_008C0506 rdata_008C0506 __asm__("rdata_008C0506");
extern NFS_COPY_READONLY Rdata_008C0536 rdata_008C0536 __asm__("rdata_008C0536");
extern NFS_COPY_READONLY Rdata_008C05B6 rdata_008C05B6 __asm__("rdata_008C05B6");
extern NFS_COPY_READONLY Rdata_008C0616 rdata_008C0616 __asm__("rdata_008C0616");
extern NFS_COPY_READONLY Rdata_008C0626 rdata_008C0626 __asm__("rdata_008C0626");
extern NFS_COPY_READONLY Rdata_008C0636 rdata_008C0636 __asm__("rdata_008C0636");
extern NFS_COPY_READONLY Rdata_008C0646 rdata_008C0646 __asm__("rdata_008C0646");
extern NFS_COPY_READONLY Rdata_008C0696 rdata_008C0696 __asm__("rdata_008C0696");
extern NFS_COPY_READONLY Rdata_008C06A6 rdata_008C06A6 __asm__("rdata_008C06A6");
extern NFS_COPY_READONLY Rdata_008C06B6 rdata_008C06B6 __asm__("rdata_008C06B6");
extern NFS_COPY_READONLY Rdata_008C06C6 rdata_008C06C6 __asm__("rdata_008C06C6");
extern NFS_COPY_READONLY Rdata_008C06D6 rdata_008C06D6 __asm__("rdata_008C06D6");
extern NFS_COPY_READONLY Rdata_008C06E6 rdata_008C06E6 __asm__("rdata_008C06E6");
extern NFS_COPY_READONLY Rdata_008C06F6 rdata_008C06F6 __asm__("rdata_008C06F6");
extern NFS_COPY_READONLY Rdata_008C0706 rdata_008C0706 __asm__("rdata_008C0706");
extern float data_008EB1F8 __asm__("data_008EB1F8");
extern float data_008EB1FC __asm__("data_008EB1FC");
extern uint32_t data_008EB28C __asm__("data_008EB28C");
extern Data_008EB290 data_008EB290 __asm__("data_008EB290");
extern Data_008EB30C data_008EB30C __asm__("data_008EB30C");
extern Data_008EB318 data_008EB318 __asm__("data_008EB318");
extern Data_008EB3A8 data_008EB3A8 __asm__("data_008EB3A8");
extern Data_008EB40C data_008EB40C __asm__("data_008EB40C");
extern Data_008EB420 data_008EB420 __asm__("data_008EB420");
extern Data_008EB434 data_008EB434 __asm__("data_008EB434");
extern Data_008EB4C0 data_008EB4C0 __asm__("data_008EB4C0");
extern Data_008EB4D4 data_008EB4D4 __asm__("data_008EB4D4");
extern Data_008EB4E8 data_008EB4E8 __asm__("data_008EB4E8");
extern Data_008EB4FC data_008EB4FC __asm__("data_008EB4FC");
extern Data_008EB5A8 data_008EB5A8 __asm__("data_008EB5A8");
extern Data_008EB5BC data_008EB5BC __asm__("data_008EB5BC");
extern Data_008EB5D0 data_008EB5D0 __asm__("data_008EB5D0");
extern Data_008EC0F0 data_008EC0F0 __asm__("data_008EC0F0");
extern Data_0090D5F4 data_0090D5F4 __asm__("data_0090D5F4");
extern Data_0090D5FA data_0090D5FA __asm__("data_0090D5FA");
extern float data_0090D5FC __asm__("data_0090D5FC");
extern Data_0090D600 data_0090D600 __asm__("data_0090D600");
extern Data_0090D608 data_0090D608 __asm__("data_0090D608");
extern uint32_t data_0090D60C __asm__("data_0090D60C");
extern uint8_t data_0090D610 __asm__("data_0090D610");
extern Data_0090D611 data_0090D611 __asm__("data_0090D611");
extern float data_0090D614 __asm__("data_0090D614");
extern float data_0090D618 __asm__("data_0090D618");
extern Data_0090D61C data_0090D61C __asm__("data_0090D61C");
extern Data_0090D621 data_0090D621 __asm__("data_0090D621");
extern Data_0090D660 data_0090D660 __asm__("data_0090D660");
extern uint32_t data_0090D6F0 __asm__("data_0090D6F0");
extern Data_0090D73C data_0090D73C __asm__("data_0090D73C");
extern NfsPtr data_0090D8EC __asm__("data_0090D8EC");
extern float data_0090D970 __asm__("data_0090D970");
extern uint32_t data_0090D974 __asm__("data_0090D974");
extern uint32_t data_0090D978 __asm__("data_0090D978");
extern uint32_t data_0090D97C __asm__("data_0090D97C");
extern uint32_t data_0090D980 __asm__("data_0090D980");
extern uint32_t data_0090D984 __asm__("data_0090D984");
extern uint32_t data_0090D988 __asm__("data_0090D988");
extern uint32_t data_0090D98C __asm__("data_0090D98C");
extern uint32_t data_0090D990 __asm__("data_0090D990");
extern uint32_t data_0090D9A0 __asm__("data_0090D9A0");
extern uint32_t data_0090D9A4 __asm__("data_0090D9A4");
extern Data_0090D9A8 data_0090D9A8 __asm__("data_0090D9A8");
extern Bss_009203AC bss_009203AC __asm__("bss_009203AC");
extern uint32_t bss_009B38CC __asm__("bss_009B38CC");

// The same objects as bytes, for NFS_AT: an address of the object and
// nothing said of its type, as the address was before it had a name.
// A file names an object one way or the other, never both: two
// declarations of one symbol are two objects to GCC.
using VehicleQueryInterfaceTablesData = NfsCodePtr[5];
static_assert(sizeof(VehicleQueryInterfaceTablesData) == 0x14);

struct __attribute__((packed)) HelicopterExitActionNameData {
    char field_00[17];
    uint8_t unk_11[3];
};
static_assert(sizeof(HelicopterExitActionNameData) == 0x14);

using TrafficActionNameData = char[16];
static_assert(sizeof(TrafficActionNameData) == 0x10);

struct __attribute__((packed)) HelicopterPursuitActionConstantsData {
    float minimumOffroadReach;
    char factoryName[20];
};
static_assert(sizeof(HelicopterPursuitActionConstantsData) == 0x18);

struct __attribute__((packed)) TooDamagedActionNameData {
    char field_00[19];
    uint8_t unk_13[1];
};
static_assert(sizeof(TooDamagedActionNameData) == 0x14);

using TrafficDamageGoalTableData = NfsCodePtr[4];
static_assert(sizeof(TrafficDamageGoalTableData) == 0x10);

struct __attribute__((packed)) GetUnstuckActionNameData {
    char field_00[19];
    uint8_t unk_13[1];
};
static_assert(sizeof(GetUnstuckActionNameData) == 0x14);

using PursuitGoalTableData = NfsCodePtr[4];
static_assert(sizeof(PursuitGoalTableData) == 0x10);

using PursuitVariantGoalTablesData = NfsCodePtr[8];
static_assert(sizeof(PursuitVariantGoalTablesData) == 0x20);

using RaceGoalAndVehicleQueryTablesData = NfsCodePtr[94];
static_assert(sizeof(RaceGoalAndVehicleQueryTablesData) == 0x178);

extern NFS_COPY_READONLY VehicleQueryInterfaceTablesData vehicleQueryInterfaceTables __asm__("vehicleQueryInterfaceTables");
extern NFS_COPY_READONLY HelicopterExitActionNameData helicopterExitActionName __asm__("helicopterExitActionName");
extern NFS_COPY_READONLY TrafficActionNameData trafficActionName __asm__("trafficActionName");
extern NFS_COPY_READONLY HelicopterPursuitActionConstantsData helicopterPursuitActionConstants __asm__("helicopterPursuitActionConstants");
extern NFS_COPY_READONLY float boxInRearReachScale __asm__("boxInRearReachScale");
extern NFS_COPY_READONLY float boxInLeftReachScale __asm__("boxInLeftReachScale");
extern NFS_COPY_READONLY TooDamagedActionNameData tooDamagedActionName __asm__("tooDamagedActionName");
extern NFS_COPY_READONLY TrafficDamageGoalTableData trafficDamageGoalTable __asm__("trafficDamageGoalTable");
extern NFS_COPY_READONLY GetUnstuckActionNameData getUnstuckActionName __asm__("getUnstuckActionName");
extern NFS_COPY_READONLY PursuitGoalTableData pursuitGoalTable __asm__("pursuitGoalTable");
extern NFS_COPY_READONLY PursuitVariantGoalTablesData pursuitVariantGoalTables __asm__("pursuitVariantGoalTables");
extern NFS_COPY_READONLY RaceGoalAndVehicleQueryTablesData raceGoalAndVehicleQueryTables __asm__("raceGoalAndVehicleQueryTables");

namespace raw {
extern unsigned char pursuitFormationReachScale[] __asm__("pursuitFormationReachScale");
extern unsigned char aiOneFifth[] __asm__("aiOneFifth");
extern unsigned char aiPursuitSeven[] __asm__("aiPursuitSeven");
extern unsigned char rdata_008905FC[] __asm__("rdata_008905FC");
extern unsigned char rdata_00890604[] __asm__("rdata_00890604");
extern unsigned char rdata_00890614[] __asm__("rdata_00890614");
extern unsigned char rdata_00890624[] __asm__("rdata_00890624");
extern unsigned char rdata_0089062C[] __asm__("rdata_0089062C");
extern unsigned char rdata_00890648[] __asm__("rdata_00890648");
extern unsigned char rdata_0089064C[] __asm__("rdata_0089064C");
extern unsigned char rdata_00890658[] __asm__("rdata_00890658");
extern unsigned char rdata_00890694[] __asm__("rdata_00890694");
extern unsigned char rdata_008906A0[] __asm__("rdata_008906A0");
extern unsigned char rdata_008906CC[] __asm__("rdata_008906CC");
extern unsigned char rdata_00890724[] __asm__("rdata_00890724");
extern unsigned char rdata_00890730[] __asm__("rdata_00890730");
extern unsigned char rdata_00890808[] __asm__("rdata_00890808");
extern unsigned char rdata_00890810[] __asm__("rdata_00890810");
extern unsigned char rdata_00890840[] __asm__("rdata_00890840");
extern unsigned char rdata_00890884[] __asm__("rdata_00890884");
extern unsigned char rdata_008908A8[] __asm__("rdata_008908A8");
extern unsigned char rdata_008908BC[] __asm__("rdata_008908BC");
extern unsigned char rdata_00890904[] __asm__("rdata_00890904");
extern unsigned char rdata_0089091C[] __asm__("rdata_0089091C");
extern unsigned char rdata_0089092C[] __asm__("rdata_0089092C");
extern unsigned char rdata_0089098C[] __asm__("rdata_0089098C");
extern unsigned char rdata_00890CD8[] __asm__("rdata_00890CD8");
extern unsigned char rdata_00890CDC[] __asm__("rdata_00890CDC");
extern unsigned char rdata_00890D40[] __asm__("rdata_00890D40");
extern unsigned char rdata_00890D54[] __asm__("rdata_00890D54");
extern unsigned char rdata_00890D58[] __asm__("rdata_00890D58");
extern unsigned char rdata_00890D5C[] __asm__("rdata_00890D5C");
extern unsigned char rdata_00890D64[] __asm__("rdata_00890D64");
extern unsigned char rdata_00890D68[] __asm__("rdata_00890D68");
extern unsigned char rdata_00890DB0[] __asm__("rdata_00890DB0");
extern unsigned char rdata_00890DB4[] __asm__("rdata_00890DB4");
extern unsigned char rdata_00890DC8[] __asm__("rdata_00890DC8");
extern unsigned char rdata_00890DD4[] __asm__("rdata_00890DD4");
extern unsigned char rdata_00890DE8[] __asm__("rdata_00890DE8");
extern unsigned char rdata_00890E00[] __asm__("rdata_00890E00");
extern unsigned char rdata_00890E08[] __asm__("rdata_00890E08");
extern unsigned char rdata_00890E28[] __asm__("rdata_00890E28");
extern unsigned char rdata_00890EA0[] __asm__("rdata_00890EA0");
extern unsigned char rdata_00890F8C[] __asm__("rdata_00890F8C");
extern unsigned char rdata_00890F90[] __asm__("rdata_00890F90");
extern unsigned char rdata_00890F94[] __asm__("rdata_00890F94");
extern unsigned char rdata_00890FD4[] __asm__("rdata_00890FD4");
extern unsigned char rdata_00890FEC[] __asm__("rdata_00890FEC");
extern unsigned char rdata_00891000[] __asm__("rdata_00891000");
extern unsigned char rdata_00891038[] __asm__("rdata_00891038");
extern unsigned char rdata_0089103C[] __asm__("rdata_0089103C");
extern unsigned char rdata_0089106C[] __asm__("rdata_0089106C");
extern unsigned char rdata_00891070[] __asm__("rdata_00891070");
extern unsigned char rdata_00891074[] __asm__("rdata_00891074");
extern unsigned char rdata_00891080[] __asm__("rdata_00891080");
extern unsigned char rdata_00891088[] __asm__("rdata_00891088");
extern unsigned char rdata_008910B8[] __asm__("rdata_008910B8");
extern unsigned char rdata_008910C0[] __asm__("rdata_008910C0");
extern unsigned char rdata_008910C8[] __asm__("rdata_008910C8");
extern unsigned char rdata_008910D4[] __asm__("rdata_008910D4");
extern unsigned char rdata_008910D8[] __asm__("rdata_008910D8");
extern unsigned char rdata_008910E0[] __asm__("rdata_008910E0");
extern unsigned char rdata_008910E4[] __asm__("rdata_008910E4");
extern unsigned char rdata_008910F4[] __asm__("rdata_008910F4");
extern unsigned char rdata_008910FC[] __asm__("rdata_008910FC");
extern unsigned char rdata_00891104[] __asm__("rdata_00891104");
extern unsigned char rdata_0089113C[] __asm__("rdata_0089113C");
extern unsigned char rdata_00891150[] __asm__("rdata_00891150");
extern unsigned char rdata_00891160[] __asm__("rdata_00891160");
extern unsigned char rdata_00891174[] __asm__("rdata_00891174");
extern unsigned char rdata_008911B4[] __asm__("rdata_008911B4");
extern unsigned char rdata_008911CC[] __asm__("rdata_008911CC");
extern unsigned char rdata_0089125C[] __asm__("rdata_0089125C");
extern unsigned char rdata_00891300[] __asm__("rdata_00891300");
extern unsigned char rdata_00891304[] __asm__("rdata_00891304");
extern unsigned char rdata_0089134C[] __asm__("rdata_0089134C");
extern unsigned char rdata_008913E4[] __asm__("rdata_008913E4");
extern unsigned char rdata_00891520[] __asm__("rdata_00891520");
extern unsigned char rdata_00891524[] __asm__("rdata_00891524");
extern unsigned char rdata_00891530[] __asm__("rdata_00891530");
extern unsigned char rdata_00891540[] __asm__("rdata_00891540");
extern unsigned char rdata_00891550[] __asm__("rdata_00891550");
extern unsigned char rdata_008915AC[] __asm__("rdata_008915AC");
extern unsigned char rdata_008915F4[] __asm__("rdata_008915F4");
extern unsigned char rdata_008915F8[] __asm__("rdata_008915F8");
extern unsigned char rdata_008915FC[] __asm__("rdata_008915FC");
extern unsigned char rdata_00891600[] __asm__("rdata_00891600");
extern unsigned char rdata_00891604[] __asm__("rdata_00891604");
extern unsigned char rdata_0089160C[] __asm__("rdata_0089160C");
extern unsigned char rdata_00891610[] __asm__("rdata_00891610");
extern unsigned char rdata_00891614[] __asm__("rdata_00891614");
extern unsigned char rdata_00891618[] __asm__("rdata_00891618");
extern unsigned char rdata_0089161C[] __asm__("rdata_0089161C");
extern unsigned char rdata_00891620[] __asm__("rdata_00891620");
extern unsigned char rdata_00891624[] __asm__("rdata_00891624");
extern unsigned char rdata_00891638[] __asm__("rdata_00891638");
extern unsigned char rdata_0089163C[] __asm__("rdata_0089163C");
extern unsigned char rdata_00891640[] __asm__("rdata_00891640");
extern unsigned char rdata_00891648[] __asm__("rdata_00891648");
extern unsigned char rdata_00891650[] __asm__("rdata_00891650");
extern unsigned char rdata_00891674[] __asm__("rdata_00891674");
extern unsigned char rdata_0089167C[] __asm__("rdata_0089167C");
extern unsigned char rdata_00891680[] __asm__("rdata_00891680");
extern unsigned char rdata_00891694[] __asm__("rdata_00891694");
extern unsigned char rdata_008916B0[] __asm__("rdata_008916B0");
extern unsigned char rdata_008916C4[] __asm__("rdata_008916C4");
extern unsigned char rdata_00891984[] __asm__("rdata_00891984");
extern unsigned char rdata_0089198C[] __asm__("rdata_0089198C");
extern unsigned char rdata_00891990[] __asm__("rdata_00891990");
extern unsigned char rdata_0089293C[] __asm__("rdata_0089293C");
extern unsigned char rdata_00892BAC[] __asm__("rdata_00892BAC");
extern unsigned char rdata_00892BC4[] __asm__("rdata_00892BC4");
extern unsigned char rdata_00892BD0[] __asm__("rdata_00892BD0");
extern unsigned char rdata_00892BE0[] __asm__("rdata_00892BE0");
extern unsigned char rdata_00892BF0[] __asm__("rdata_00892BF0");
extern unsigned char rdata_00892C24[] __asm__("rdata_00892C24");
extern unsigned char rdata_00892C4C[] __asm__("rdata_00892C4C");
extern unsigned char rdata_00892C64[] __asm__("rdata_00892C64");
extern unsigned char rdata_00892C74[] __asm__("rdata_00892C74");
extern unsigned char rdata_00892C98[] __asm__("rdata_00892C98");
extern unsigned char rdata_00892CC4[] __asm__("rdata_00892CC4");
extern unsigned char rdata_00892CD8[] __asm__("rdata_00892CD8");
extern unsigned char rdata_00892CE8[] __asm__("rdata_00892CE8");
extern unsigned char rdata_00892FB0[] __asm__("rdata_00892FB0");
extern unsigned char rdata_00892FB8[] __asm__("rdata_00892FB8");
extern unsigned char rdata_00892FC0[] __asm__("rdata_00892FC0");
extern unsigned char rdata_00892FD8[] __asm__("rdata_00892FD8");
extern unsigned char rdata_0089302C[] __asm__("rdata_0089302C");
extern unsigned char rdata_0089303C[] __asm__("rdata_0089303C");
extern unsigned char rdata_0089304C[] __asm__("rdata_0089304C");
extern unsigned char rdata_0089305C[] __asm__("rdata_0089305C");
extern unsigned char rdata_00893070[] __asm__("rdata_00893070");
extern unsigned char rdata_008AAA2C[] __asm__("rdata_008AAA2C");
extern unsigned char rdata_008AFFE0[] __asm__("rdata_008AFFE0");
extern unsigned char rdata_008AFFE4[] __asm__("rdata_008AFFE4");
extern unsigned char rdata_008B0668[] __asm__("rdata_008B0668");
extern unsigned char rdata_008BF27C[] __asm__("rdata_008BF27C");
extern unsigned char rdata_008BF2A4[] __asm__("rdata_008BF2A4");
extern unsigned char rdata_008BF546[] __asm__("rdata_008BF546");
extern unsigned char rdata_008BF556[] __asm__("rdata_008BF556");
extern unsigned char rdata_008BF685[] __asm__("rdata_008BF685");
extern unsigned char rdata_008C0136[] __asm__("rdata_008C0136");
extern unsigned char rdata_008C03C6[] __asm__("rdata_008C03C6");
extern unsigned char rdata_008C04A6[] __asm__("rdata_008C04A6");
extern unsigned char rdata_008C04B6[] __asm__("rdata_008C04B6");
extern unsigned char rdata_008C04C6[] __asm__("rdata_008C04C6");
extern unsigned char rdata_008C04D6[] __asm__("rdata_008C04D6");
extern unsigned char rdata_008C04E6[] __asm__("rdata_008C04E6");
extern unsigned char rdata_008C04F6[] __asm__("rdata_008C04F6");
extern unsigned char rdata_008C0506[] __asm__("rdata_008C0506");
extern unsigned char rdata_008C0536[] __asm__("rdata_008C0536");
extern unsigned char rdata_008C05B6[] __asm__("rdata_008C05B6");
extern unsigned char rdata_008C0616[] __asm__("rdata_008C0616");
extern unsigned char rdata_008C0626[] __asm__("rdata_008C0626");
extern unsigned char rdata_008C0636[] __asm__("rdata_008C0636");
extern unsigned char rdata_008C0646[] __asm__("rdata_008C0646");
extern unsigned char rdata_008C0696[] __asm__("rdata_008C0696");
extern unsigned char rdata_008C06A6[] __asm__("rdata_008C06A6");
extern unsigned char rdata_008C06B6[] __asm__("rdata_008C06B6");
extern unsigned char rdata_008C06C6[] __asm__("rdata_008C06C6");
extern unsigned char rdata_008C06D6[] __asm__("rdata_008C06D6");
extern unsigned char rdata_008C06E6[] __asm__("rdata_008C06E6");
extern unsigned char rdata_008C06F6[] __asm__("rdata_008C06F6");
extern unsigned char rdata_008C0706[] __asm__("rdata_008C0706");
extern unsigned char data_008EB1F8[] __asm__("data_008EB1F8");
extern unsigned char data_008EB1FC[] __asm__("data_008EB1FC");
extern unsigned char data_008EB28C[] __asm__("data_008EB28C");
extern unsigned char data_008EB290[] __asm__("data_008EB290");
extern unsigned char data_008EB30C[] __asm__("data_008EB30C");
extern unsigned char data_008EB318[] __asm__("data_008EB318");
extern unsigned char data_008EB3A8[] __asm__("data_008EB3A8");
extern unsigned char data_008EB40C[] __asm__("data_008EB40C");
extern unsigned char data_008EB420[] __asm__("data_008EB420");
extern unsigned char data_008EB434[] __asm__("data_008EB434");
extern unsigned char data_008EB4C0[] __asm__("data_008EB4C0");
extern unsigned char data_008EB4D4[] __asm__("data_008EB4D4");
extern unsigned char data_008EB4E8[] __asm__("data_008EB4E8");
extern unsigned char data_008EB4FC[] __asm__("data_008EB4FC");
extern unsigned char data_008EB5A8[] __asm__("data_008EB5A8");
extern unsigned char data_008EB5BC[] __asm__("data_008EB5BC");
extern unsigned char data_008EB5D0[] __asm__("data_008EB5D0");
extern unsigned char data_008EC0F0[] __asm__("data_008EC0F0");
extern unsigned char data_0090D5F4[] __asm__("data_0090D5F4");
extern unsigned char data_0090D5FA[] __asm__("data_0090D5FA");
extern unsigned char data_0090D5FC[] __asm__("data_0090D5FC");
extern unsigned char data_0090D600[] __asm__("data_0090D600");
extern unsigned char data_0090D608[] __asm__("data_0090D608");
extern unsigned char data_0090D60C[] __asm__("data_0090D60C");
extern unsigned char data_0090D610[] __asm__("data_0090D610");
extern unsigned char data_0090D611[] __asm__("data_0090D611");
extern unsigned char data_0090D614[] __asm__("data_0090D614");
extern unsigned char data_0090D618[] __asm__("data_0090D618");
extern unsigned char data_0090D61C[] __asm__("data_0090D61C");
extern unsigned char data_0090D621[] __asm__("data_0090D621");
extern unsigned char data_0090D660[] __asm__("data_0090D660");
extern unsigned char data_0090D6F0[] __asm__("data_0090D6F0");
extern unsigned char data_0090D73C[] __asm__("data_0090D73C");
extern unsigned char data_0090D8EC[] __asm__("data_0090D8EC");
extern unsigned char data_0090D970[] __asm__("data_0090D970");
extern unsigned char data_0090D974[] __asm__("data_0090D974");
extern unsigned char data_0090D978[] __asm__("data_0090D978");
extern unsigned char data_0090D97C[] __asm__("data_0090D97C");
extern unsigned char data_0090D980[] __asm__("data_0090D980");
extern unsigned char data_0090D984[] __asm__("data_0090D984");
extern unsigned char data_0090D988[] __asm__("data_0090D988");
extern unsigned char data_0090D98C[] __asm__("data_0090D98C");
extern unsigned char data_0090D990[] __asm__("data_0090D990");
extern unsigned char data_0090D9A0[] __asm__("data_0090D9A0");
extern unsigned char data_0090D9A4[] __asm__("data_0090D9A4");
extern unsigned char data_0090D9A8[] __asm__("data_0090D9A8");
extern unsigned char bss_009203AC[] __asm__("bss_009203AC");
extern unsigned char bss_009B38CC[] __asm__("bss_009B38CC");
extern unsigned char vehicleQueryInterfaceTables[] __asm__("vehicleQueryInterfaceTables");
extern unsigned char helicopterExitActionName[] __asm__("helicopterExitActionName");
extern unsigned char trafficActionName[] __asm__("trafficActionName");
extern unsigned char helicopterPursuitActionConstants[] __asm__("helicopterPursuitActionConstants");
extern unsigned char boxInRearReachScale[] __asm__("boxInRearReachScale");
extern unsigned char boxInLeftReachScale[] __asm__("boxInLeftReachScale");
extern unsigned char tooDamagedActionName[] __asm__("tooDamagedActionName");
extern unsigned char trafficDamageGoalTable[] __asm__("trafficDamageGoalTable");
extern unsigned char getUnstuckActionName[] __asm__("getUnstuckActionName");
extern unsigned char pursuitGoalTable[] __asm__("pursuitGoalTable");
extern unsigned char pursuitVariantGoalTables[] __asm__("pursuitVariantGoalTables");
extern unsigned char raceGoalAndVehicleQueryTables[] __asm__("raceGoalAndVehicleQueryTables");
}  // namespace raw

// The original's address of each label: the label is the address.
namespace at {
inline constexpr unsigned pursuitFormationReachScale = 0x008908E8u;
inline constexpr unsigned aiOneFifth = 0x00890864u;
inline constexpr unsigned aiPursuitSeven = 0x00890858u;
inline constexpr unsigned rdata_008905FC = 0x008905FCu;
inline constexpr unsigned rdata_00890604 = 0x00890604u;
inline constexpr unsigned rdata_00890614 = 0x00890614u;
inline constexpr unsigned rdata_00890624 = 0x00890624u;
inline constexpr unsigned rdata_0089062C = 0x0089062Cu;
inline constexpr unsigned rdata_00890648 = 0x00890648u;
inline constexpr unsigned rdata_0089064C = 0x0089064Cu;
inline constexpr unsigned rdata_00890658 = 0x00890658u;
inline constexpr unsigned rdata_00890694 = 0x00890694u;
inline constexpr unsigned rdata_008906A0 = 0x008906A0u;
inline constexpr unsigned rdata_008906CC = 0x008906CCu;
inline constexpr unsigned rdata_00890724 = 0x00890724u;
inline constexpr unsigned rdata_00890730 = 0x00890730u;
inline constexpr unsigned rdata_00890808 = 0x00890808u;
inline constexpr unsigned rdata_00890810 = 0x00890810u;
inline constexpr unsigned rdata_00890840 = 0x00890840u;
inline constexpr unsigned rdata_00890884 = 0x00890884u;
inline constexpr unsigned rdata_008908A8 = 0x008908A8u;
inline constexpr unsigned rdata_008908BC = 0x008908BCu;
inline constexpr unsigned rdata_00890904 = 0x00890904u;
inline constexpr unsigned rdata_0089091C = 0x0089091Cu;
inline constexpr unsigned rdata_0089092C = 0x0089092Cu;
inline constexpr unsigned rdata_0089098C = 0x0089098Cu;
inline constexpr unsigned rdata_00890CD8 = 0x00890CD8u;
inline constexpr unsigned rdata_00890CDC = 0x00890CDCu;
inline constexpr unsigned rdata_00890D40 = 0x00890D40u;
inline constexpr unsigned rdata_00890D54 = 0x00890D54u;
inline constexpr unsigned rdata_00890D58 = 0x00890D58u;
inline constexpr unsigned rdata_00890D5C = 0x00890D5Cu;
inline constexpr unsigned rdata_00890D64 = 0x00890D64u;
inline constexpr unsigned rdata_00890D68 = 0x00890D68u;
inline constexpr unsigned rdata_00890DB0 = 0x00890DB0u;
inline constexpr unsigned rdata_00890DB4 = 0x00890DB4u;
inline constexpr unsigned rdata_00890DC8 = 0x00890DC8u;
inline constexpr unsigned rdata_00890DD4 = 0x00890DD4u;
inline constexpr unsigned rdata_00890DE8 = 0x00890DE8u;
inline constexpr unsigned rdata_00890E00 = 0x00890E00u;
inline constexpr unsigned rdata_00890E08 = 0x00890E08u;
inline constexpr unsigned rdata_00890E28 = 0x00890E28u;
inline constexpr unsigned rdata_00890EA0 = 0x00890EA0u;
inline constexpr unsigned rdata_00890F8C = 0x00890F8Cu;
inline constexpr unsigned rdata_00890F90 = 0x00890F90u;
inline constexpr unsigned rdata_00890F94 = 0x00890F94u;
inline constexpr unsigned rdata_00890FD4 = 0x00890FD4u;
inline constexpr unsigned rdata_00890FEC = 0x00890FECu;
inline constexpr unsigned rdata_00891000 = 0x00891000u;
inline constexpr unsigned rdata_00891038 = 0x00891038u;
inline constexpr unsigned rdata_0089103C = 0x0089103Cu;
inline constexpr unsigned rdata_0089106C = 0x0089106Cu;
inline constexpr unsigned rdata_00891070 = 0x00891070u;
inline constexpr unsigned rdata_00891074 = 0x00891074u;
inline constexpr unsigned rdata_00891080 = 0x00891080u;
inline constexpr unsigned rdata_00891088 = 0x00891088u;
inline constexpr unsigned rdata_008910B8 = 0x008910B8u;
inline constexpr unsigned rdata_008910C0 = 0x008910C0u;
inline constexpr unsigned rdata_008910C8 = 0x008910C8u;
inline constexpr unsigned rdata_008910D4 = 0x008910D4u;
inline constexpr unsigned rdata_008910D8 = 0x008910D8u;
inline constexpr unsigned rdata_008910E0 = 0x008910E0u;
inline constexpr unsigned rdata_008910E4 = 0x008910E4u;
inline constexpr unsigned rdata_008910F4 = 0x008910F4u;
inline constexpr unsigned rdata_008910FC = 0x008910FCu;
inline constexpr unsigned rdata_00891104 = 0x00891104u;
inline constexpr unsigned rdata_0089113C = 0x0089113Cu;
inline constexpr unsigned rdata_00891150 = 0x00891150u;
inline constexpr unsigned rdata_00891160 = 0x00891160u;
inline constexpr unsigned rdata_00891174 = 0x00891174u;
inline constexpr unsigned rdata_008911B4 = 0x008911B4u;
inline constexpr unsigned rdata_008911CC = 0x008911CCu;
inline constexpr unsigned rdata_0089125C = 0x0089125Cu;
inline constexpr unsigned rdata_00891300 = 0x00891300u;
inline constexpr unsigned rdata_00891304 = 0x00891304u;
inline constexpr unsigned rdata_0089134C = 0x0089134Cu;
inline constexpr unsigned rdata_008913E4 = 0x008913E4u;
inline constexpr unsigned rdata_00891520 = 0x00891520u;
inline constexpr unsigned rdata_00891524 = 0x00891524u;
inline constexpr unsigned rdata_00891530 = 0x00891530u;
inline constexpr unsigned rdata_00891540 = 0x00891540u;
inline constexpr unsigned rdata_00891550 = 0x00891550u;
inline constexpr unsigned rdata_008915AC = 0x008915ACu;
inline constexpr unsigned rdata_008915F4 = 0x008915F4u;
inline constexpr unsigned rdata_008915F8 = 0x008915F8u;
inline constexpr unsigned rdata_008915FC = 0x008915FCu;
inline constexpr unsigned rdata_00891600 = 0x00891600u;
inline constexpr unsigned rdata_00891604 = 0x00891604u;
inline constexpr unsigned rdata_0089160C = 0x0089160Cu;
inline constexpr unsigned rdata_00891610 = 0x00891610u;
inline constexpr unsigned rdata_00891614 = 0x00891614u;
inline constexpr unsigned rdata_00891618 = 0x00891618u;
inline constexpr unsigned rdata_0089161C = 0x0089161Cu;
inline constexpr unsigned rdata_00891620 = 0x00891620u;
inline constexpr unsigned rdata_00891624 = 0x00891624u;
inline constexpr unsigned rdata_00891638 = 0x00891638u;
inline constexpr unsigned rdata_0089163C = 0x0089163Cu;
inline constexpr unsigned rdata_00891640 = 0x00891640u;
inline constexpr unsigned rdata_00891648 = 0x00891648u;
inline constexpr unsigned rdata_00891650 = 0x00891650u;
inline constexpr unsigned rdata_00891674 = 0x00891674u;
inline constexpr unsigned rdata_0089167C = 0x0089167Cu;
inline constexpr unsigned rdata_00891680 = 0x00891680u;
inline constexpr unsigned rdata_00891694 = 0x00891694u;
inline constexpr unsigned rdata_008916B0 = 0x008916B0u;
inline constexpr unsigned rdata_008916C4 = 0x008916C4u;
inline constexpr unsigned rdata_00891984 = 0x00891984u;
inline constexpr unsigned rdata_0089198C = 0x0089198Cu;
inline constexpr unsigned rdata_00891990 = 0x00891990u;
inline constexpr unsigned rdata_0089293C = 0x0089293Cu;
inline constexpr unsigned rdata_00892BAC = 0x00892BACu;
inline constexpr unsigned rdata_00892BC4 = 0x00892BC4u;
inline constexpr unsigned rdata_00892BD0 = 0x00892BD0u;
inline constexpr unsigned rdata_00892BE0 = 0x00892BE0u;
inline constexpr unsigned rdata_00892BF0 = 0x00892BF0u;
inline constexpr unsigned rdata_00892C24 = 0x00892C24u;
inline constexpr unsigned rdata_00892C4C = 0x00892C4Cu;
inline constexpr unsigned rdata_00892C64 = 0x00892C64u;
inline constexpr unsigned rdata_00892C74 = 0x00892C74u;
inline constexpr unsigned rdata_00892C98 = 0x00892C98u;
inline constexpr unsigned rdata_00892CC4 = 0x00892CC4u;
inline constexpr unsigned rdata_00892CD8 = 0x00892CD8u;
inline constexpr unsigned rdata_00892CE8 = 0x00892CE8u;
inline constexpr unsigned rdata_00892FB0 = 0x00892FB0u;
inline constexpr unsigned rdata_00892FB8 = 0x00892FB8u;
inline constexpr unsigned rdata_00892FC0 = 0x00892FC0u;
inline constexpr unsigned rdata_00892FD8 = 0x00892FD8u;
inline constexpr unsigned rdata_0089302C = 0x0089302Cu;
inline constexpr unsigned rdata_0089303C = 0x0089303Cu;
inline constexpr unsigned rdata_0089304C = 0x0089304Cu;
inline constexpr unsigned rdata_0089305C = 0x0089305Cu;
inline constexpr unsigned rdata_00893070 = 0x00893070u;
inline constexpr unsigned rdata_008AAA2C = 0x008AAA2Cu;
inline constexpr unsigned rdata_008AFFE0 = 0x008AFFE0u;
inline constexpr unsigned rdata_008AFFE4 = 0x008AFFE4u;
inline constexpr unsigned rdata_008B0668 = 0x008B0668u;
inline constexpr unsigned rdata_008BF27C = 0x008BF27Cu;
inline constexpr unsigned rdata_008BF2A4 = 0x008BF2A4u;
inline constexpr unsigned rdata_008BF546 = 0x008BF546u;
inline constexpr unsigned rdata_008BF556 = 0x008BF556u;
inline constexpr unsigned rdata_008BF685 = 0x008BF685u;
inline constexpr unsigned rdata_008C0136 = 0x008C0136u;
inline constexpr unsigned rdata_008C03C6 = 0x008C03C6u;
inline constexpr unsigned rdata_008C04A6 = 0x008C04A6u;
inline constexpr unsigned rdata_008C04B6 = 0x008C04B6u;
inline constexpr unsigned rdata_008C04C6 = 0x008C04C6u;
inline constexpr unsigned rdata_008C04D6 = 0x008C04D6u;
inline constexpr unsigned rdata_008C04E6 = 0x008C04E6u;
inline constexpr unsigned rdata_008C04F6 = 0x008C04F6u;
inline constexpr unsigned rdata_008C0506 = 0x008C0506u;
inline constexpr unsigned rdata_008C0536 = 0x008C0536u;
inline constexpr unsigned rdata_008C05B6 = 0x008C05B6u;
inline constexpr unsigned rdata_008C0616 = 0x008C0616u;
inline constexpr unsigned rdata_008C0626 = 0x008C0626u;
inline constexpr unsigned rdata_008C0636 = 0x008C0636u;
inline constexpr unsigned rdata_008C0646 = 0x008C0646u;
inline constexpr unsigned rdata_008C0696 = 0x008C0696u;
inline constexpr unsigned rdata_008C06A6 = 0x008C06A6u;
inline constexpr unsigned rdata_008C06B6 = 0x008C06B6u;
inline constexpr unsigned rdata_008C06C6 = 0x008C06C6u;
inline constexpr unsigned rdata_008C06D6 = 0x008C06D6u;
inline constexpr unsigned rdata_008C06E6 = 0x008C06E6u;
inline constexpr unsigned rdata_008C06F6 = 0x008C06F6u;
inline constexpr unsigned rdata_008C0706 = 0x008C0706u;
inline constexpr unsigned data_008EB1F8 = 0x008EB1F8u;
inline constexpr unsigned data_008EB1FC = 0x008EB1FCu;
inline constexpr unsigned data_008EB28C = 0x008EB28Cu;
inline constexpr unsigned data_008EB290 = 0x008EB290u;
inline constexpr unsigned data_008EB30C = 0x008EB30Cu;
inline constexpr unsigned data_008EB318 = 0x008EB318u;
inline constexpr unsigned data_008EB3A8 = 0x008EB3A8u;
inline constexpr unsigned data_008EB40C = 0x008EB40Cu;
inline constexpr unsigned data_008EB420 = 0x008EB420u;
inline constexpr unsigned data_008EB434 = 0x008EB434u;
inline constexpr unsigned data_008EB4C0 = 0x008EB4C0u;
inline constexpr unsigned data_008EB4D4 = 0x008EB4D4u;
inline constexpr unsigned data_008EB4E8 = 0x008EB4E8u;
inline constexpr unsigned data_008EB4FC = 0x008EB4FCu;
inline constexpr unsigned data_008EB5A8 = 0x008EB5A8u;
inline constexpr unsigned data_008EB5BC = 0x008EB5BCu;
inline constexpr unsigned data_008EB5D0 = 0x008EB5D0u;
inline constexpr unsigned data_008EC0F0 = 0x008EC0F0u;
inline constexpr unsigned data_0090D5F4 = 0x0090D5F4u;
inline constexpr unsigned data_0090D5FA = 0x0090D5FAu;
inline constexpr unsigned data_0090D5FC = 0x0090D5FCu;
inline constexpr unsigned data_0090D600 = 0x0090D600u;
inline constexpr unsigned data_0090D608 = 0x0090D608u;
inline constexpr unsigned data_0090D60C = 0x0090D60Cu;
inline constexpr unsigned data_0090D610 = 0x0090D610u;
inline constexpr unsigned data_0090D611 = 0x0090D611u;
inline constexpr unsigned data_0090D614 = 0x0090D614u;
inline constexpr unsigned data_0090D618 = 0x0090D618u;
inline constexpr unsigned data_0090D61C = 0x0090D61Cu;
inline constexpr unsigned data_0090D621 = 0x0090D621u;
inline constexpr unsigned data_0090D660 = 0x0090D660u;
inline constexpr unsigned data_0090D6F0 = 0x0090D6F0u;
inline constexpr unsigned data_0090D73C = 0x0090D73Cu;
inline constexpr unsigned data_0090D8EC = 0x0090D8ECu;
inline constexpr unsigned data_0090D970 = 0x0090D970u;
inline constexpr unsigned data_0090D974 = 0x0090D974u;
inline constexpr unsigned data_0090D978 = 0x0090D978u;
inline constexpr unsigned data_0090D97C = 0x0090D97Cu;
inline constexpr unsigned data_0090D980 = 0x0090D980u;
inline constexpr unsigned data_0090D984 = 0x0090D984u;
inline constexpr unsigned data_0090D988 = 0x0090D988u;
inline constexpr unsigned data_0090D98C = 0x0090D98Cu;
inline constexpr unsigned data_0090D990 = 0x0090D990u;
inline constexpr unsigned data_0090D9A0 = 0x0090D9A0u;
inline constexpr unsigned data_0090D9A4 = 0x0090D9A4u;
inline constexpr unsigned data_0090D9A8 = 0x0090D9A8u;
inline constexpr unsigned bss_009203AC = 0x009203ACu;
inline constexpr unsigned bss_009B38CC = 0x009B38CCu;
inline constexpr unsigned vehicleQueryInterfaceTables = 0x00890C10u;
inline constexpr unsigned helicopterExitActionName = 0x0089110Cu;
inline constexpr unsigned trafficActionName = 0x008912F0u;
inline constexpr unsigned helicopterPursuitActionConstants = 0x00891334u;
inline constexpr unsigned boxInRearReachScale = 0x008918C8u;
inline constexpr unsigned boxInLeftReachScale = 0x008918CCu;
inline constexpr unsigned tooDamagedActionName = 0x00892C00u;
inline constexpr unsigned trafficDamageGoalTable = 0x00892C14u;
inline constexpr unsigned getUnstuckActionName = 0x00892C38u;
inline constexpr unsigned pursuitGoalTable = 0x00892C88u;
inline constexpr unsigned pursuitVariantGoalTables = 0x00892CA4u;
inline constexpr unsigned raceGoalAndVehicleQueryTables = 0x00892D00u;
}  // namespace at

// 0x008CAFE8: Construct_43ceb0 state-0 map and FuncInfo at +8.

// 0x008CB00C: Construct_43cf40 state-0 map and FuncInfo at +8.
struct __attribute__((packed)) Rdata_008CB00C {
    int32_t next_state; NfsCodePtr action;
    uint32_t magic; int32_t max_state; NfsPtr unwind_map;
    uint32_t try_count; NfsPtr try_map; uint32_t ip_count; NfsPtr ip_map;
};
static_assert(sizeof(Rdata_008CB00C) == 36);
static_assert(offsetof(Rdata_008CB00C, magic) == 8);
static_assert(offsetof(Rdata_008CB00C, unwind_map) == 16);
extern NFS_COPY_READONLY Rdata_008CB00C NFS_COPY_NAME(rdata_008CB00C);

// 0x008C983C: TrySpawnCop_42e6c0 state-0 map and FuncInfo at +8.
struct __attribute__((packed)) Rdata_008C983C {
    int32_t next_state; NfsCodePtr action;
    uint32_t magic; int32_t max_state; NfsPtr unwind_map;
    uint32_t try_count; NfsPtr try_map; uint32_t ip_count; NfsPtr ip_map;
};
static_assert(sizeof(Rdata_008C983C) == 36);
static_assert(offsetof(Rdata_008C983C, magic) == 8);
static_assert(offsetof(Rdata_008C983C, unwind_map) == 16);
extern NFS_COPY_READONLY Rdata_008C983C NFS_COPY_NAME(rdata_008C983C);

// 0x008CB3B4: existing factory state-0 unwind map and FuncInfo at +8.
struct __attribute__((packed)) Rdata_008CB3B4 {
    int32_t next_state; NfsCodePtr action;
    uint32_t magic; int32_t max_state; NfsPtr unwind_map;
    uint32_t try_count; NfsPtr try_map; uint32_t ip_count; NfsPtr ip_map;
};
static_assert(sizeof(Rdata_008CB3B4) == 36);
static_assert(offsetof(Rdata_008CB3B4, magic) == 8);
static_assert(offsetof(Rdata_008CB3B4, unwind_map) == 16);
extern NFS_COPY_READONLY Rdata_008CB3B4 NFS_COPY_NAME(rdata_008CB3B4);

// 0x008CB07C: existing factory state-0 unwind map and FuncInfo at +8.



// 0x008C9BA0: destructor unwind map; FuncInfo at +32.
struct __attribute__((packed)) Rdata_008C9BA0 {
    struct Entry { int32_t next_state; NfsCodePtr action; } entries[4];
    uint32_t magic; int32_t max_state; NfsPtr unwind_map;
    uint32_t try_count; NfsPtr try_map; uint32_t ip_count; NfsPtr ip_map;
};
static_assert(sizeof(Rdata_008C9BA0) == 60);
static_assert(offsetof(Rdata_008C9BA0, magic) == 32);
static_assert(offsetof(Rdata_008C9BA0, unwind_map) == 40);
extern NFS_COPY_READONLY Rdata_008C9BA0 NFS_COPY_NAME(rdata_008C9BA0);


// 0x8c9818: 0x42e4a0 native unwind map and FuncInfo.

// 0x8c97f4: 0x42e420 native unwind map and FuncInfo.
struct __attribute__((packed)) Rdata_008C97F4 {
    struct Entry { int32_t next_state; NfsCodePtr action; } entries[1];
    uint32_t magic; int32_t max_state; NfsPtr unwind_map;
    uint32_t try_count; NfsPtr try_map; uint32_t ip_count; NfsPtr ip_map;
};
static_assert(sizeof(Rdata_008C97F4) == 36);
static_assert(offsetof(Rdata_008C97F4, magic) == 8);
static_assert(offsetof(Rdata_008C97F4, unwind_map) == 16);
extern NFS_COPY_READONLY Rdata_008C97F4 NFS_COPY_NAME(rdata_008C97F4);


// 0x008C88D0: 0x403e50 native two-state unwind map and FuncInfo.
struct __attribute__((packed)) Rdata_008C88D0 {
    struct Entry { int32_t next_state; NfsCodePtr action; } entries[2];
    uint32_t magic; int32_t max_state; NfsPtr unwind_map;
    uint32_t try_count; NfsPtr try_map; uint32_t ip_count; NfsPtr ip_map;
};
static_assert(sizeof(Rdata_008C88D0) == 44);
static_assert(offsetof(Rdata_008C88D0, magic) == 16);
static_assert(offsetof(Rdata_008C88D0, unwind_map) == 24);
extern NFS_COPY_READONLY Rdata_008C88D0 NFS_COPY_NAME(rdata_008C88D0);

// 0x008C88FC: 0x403ed0 native two-state unwind map and FuncInfo.
struct __attribute__((packed)) Rdata_008C88FC {
    struct Entry { int32_t next_state; NfsCodePtr action; } entries[2];
    uint32_t magic; int32_t max_state; NfsPtr unwind_map;
    uint32_t try_count; NfsPtr try_map; uint32_t ip_count; NfsPtr ip_map;
};
static_assert(sizeof(Rdata_008C88FC) == 44);
static_assert(offsetof(Rdata_008C88FC, magic) == 16);
static_assert(offsetof(Rdata_008C88FC, unwind_map) == 24);
extern NFS_COPY_READONLY Rdata_008C88FC NFS_COPY_NAME(rdata_008C88FC);

// 0x008CAD18: existing factory state-0 unwind map and FuncInfo at +8.

// 0x008CB0CC: existing factory state-0 unwind map and FuncInfo at +8.

// 0x008CB0F0: existing factory state-0 unwind map and FuncInfo at +8.

}  // namespace nfs::copy
