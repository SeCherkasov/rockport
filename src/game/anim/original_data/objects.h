// The objects of the copy of the original's data owned by `anim`, by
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
struct __attribute__((packed)) Bss_00911358 {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_00911764 {
    uint16_t unk_00;
    uint8_t unk_02[2];
};
struct __attribute__((packed)) Bss_00911E90 {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_009260D8 {
    uint32_t unk_00;
    uint8_t unk_04[52];
};
struct __attribute__((packed)) Bss_009B9E6C {
    uint8_t unk_00;
    uint8_t unk_01[3];
};
struct __attribute__((packed)) Data_008EC210 {
    float field_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Data_008EC278 {
    char field_00[11];
    uint8_t unk_0B[5];
};
using Data_008EE4E8 = uint16_t[9];
struct __attribute__((packed)) Data_008EE4FA {
    uint8_t unk_00[2];
    uint32_t unk_02[3];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Data_008EE50A {
    uint8_t unk_00[2];
    uint32_t unk_02[4];
};
struct __attribute__((packed)) Group_008EE4E8 {
    Data_008EE4E8 data_008EE4E8;
    Data_008EE4FA data_008EE4FA;
    Data_008EE50A data_008EE50A;
};
struct __attribute__((packed)) Data_008EE51C {
    NfsCodePtr field_00;
    uint32_t unk_04[2];
};
struct __attribute__((packed)) Data_008EE540 {
    uint32_t unk_00;
    uint8_t unk_04[8];
    NfsPtr field_0C;
};
struct __attribute__((packed)) Data_0090D9B4 {
    uint8_t unk_00;
    uint8_t unk_01[27];
};
struct __attribute__((packed)) Data_0090D9DC {
    NfsPtr field_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Data_0090D9EC {
    uint8_t unk_00;
    uint8_t unk_01[3];
};
struct __attribute__((packed)) Data_0090DA6C {
    uint8_t unk_00;
    uint8_t unk_01[3];
};
struct __attribute__((packed)) Data_0090DA74 {
    uint8_t unk_00;
    uint8_t unk_01[7];
};
struct __attribute__((packed)) Data_0090DA84 {
    uint8_t unk_00;
    uint8_t unk_01[7];
};
struct __attribute__((packed)) Data_0090DA98 {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Data_0090DAA8 {
    float field_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Data_0090DABC {
    uint32_t unk_00;
    NfsPtr field_04;
};
struct __attribute__((packed)) Data_0090DAE0 {
    NfsPtr field_00;
    NfsPtr field_04;
};
struct __attribute__((packed)) Data_0090DAF0 {
    NfsPtr field_00;
    NfsPtr field_04;
};
static_assert(offsetof(Data_0090DAF0, field_00) == 0x00);
static_assert(offsetof(Data_0090DAF0, field_04) == 0x04);
static_assert(sizeof(Data_0090DAF0) == 8);
struct __attribute__((packed)) Data_0090DB00 {
    NfsPtr field_00;
    NfsPtr field_04;
};
struct __attribute__((packed)) Data_0090DB24 {
    uint32_t unk_00;
    NfsPtr field_04;
};
struct __attribute__((packed)) Data_0090DCA0 {
    uint32_t unk_00;
    uint32_t unk_04;
};
struct __attribute__((packed)) Data_0090DCB0 {
    uint32_t field_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Rdata_00893368 {
    char field_00[27];
    uint8_t unk_1B[1];
};
using Rdata_00893384 = NfsCodePtr[20];
struct __attribute__((packed)) Rdata_008933E8 {
    char field_00[17];
    uint8_t unk_11[3];
    uint32_t unk_14;
};
struct __attribute__((packed)) Rdata_00893400 {
    char field_00[33];
    uint8_t unk_21[3];
};
struct __attribute__((packed)) Rdata_00893424 {
    char field_00[27];
    uint8_t unk_1B[1];
};
struct __attribute__((packed)) Rdata_00893440 {
    char field_00[26];
    uint8_t unk_1A[2];
};
struct __attribute__((packed)) Rdata_0089345C {
    char field_00[27];
    uint8_t unk_1B[1];
};
struct __attribute__((packed)) Rdata_00893478 {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_0089348C {
    char field_00[18];
    uint8_t unk_12[2];
};
struct __attribute__((packed)) Rdata_008934A0 {
    char field_00[27];
    uint8_t unk_1B[1];
};
struct __attribute__((packed)) Rdata_008934BC {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_008934C4 {
    char field_00[25];
    uint8_t unk_19[3];
};
using Rdata_00893508 = char[16];
using Rdata_00893518 = NfsCodePtr[10];
struct __attribute__((packed)) Rdata_008935A8 {
    char field_00[24];
    NfsCodePtr field_18[13];
};
using Rdata_008935F4 = char[28];
struct __attribute__((packed)) Rdata_00893610 {
    char field_00[34];
    uint8_t unk_22[2];
};
using Rdata_00893634 = char[28];
struct __attribute__((packed)) Rdata_00893650 {
    char field_00[27];
    uint8_t unk_1B[1];
};
using Rdata_0089366C = char[28];
using Rdata_00893688 = char[20];
struct __attribute__((packed)) Rdata_0089369C {
    char field_00[19];
    uint8_t unk_13[1];
};
using Rdata_008936B0 = char[28];
struct __attribute__((packed)) Rdata_008936CC {
    char field_00[26];
    uint8_t unk_1A[2];
};
struct __attribute__((packed)) Rdata_0089378C {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_0089379C {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_008937AC {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_008937BC {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_008937CC {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_008937DC {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_008937EC {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_008937FC {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_0089380C {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_0089381C {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_0089382C {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_0089383C {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_0089384C {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_0089385C {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_0089386C {
    char field_00[15];
    uint8_t unk_0F[1];
    NfsCodePtr field_10[2];
};
struct __attribute__((packed)) Rdata_00893884 {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_0089388C {
    char field_00[15];
    uint8_t unk_0F[1];
    NfsCodePtr field_10;
};
struct __attribute__((packed)) Rdata_008938AC {
    char field_00[29];
    uint8_t unk_1D[3];
};
struct __attribute__((packed)) Rdata_008938CC {
    char field_00[16];
    NfsCodePtr field_10;
};
struct __attribute__((packed)) Rdata_00893908 {
    char field_00[23];
    uint8_t unk_17[1];
};
struct __attribute__((packed)) Rdata_00893920 {
    char field_00[33];
    uint8_t unk_21[3];
};
struct __attribute__((packed)) Rdata_00893944 {
    char field_00[29];
    uint8_t unk_1D[3];
};
struct __attribute__((packed)) Rdata_00893964 {
    char field_00[25];
    uint8_t unk_19[3];
};
struct __attribute__((packed)) Rdata_00893AC8 {
    char field_00[5];
    uint8_t unk_05[3];
};
using Rdata_00893AF4 = NfsCodePtr[15];
struct __attribute__((packed)) Rdata_00893B30 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_00893B38 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_00893B48 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_00895450 {
    float field_00;
    char field_04[6];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_00895478 {
    char field_00[14];
    uint8_t unk_0E;
    uint8_t unk_0F;
};
struct __attribute__((packed)) Rdata_00895490 {
    char field_00[9];
    uint8_t unk_09;
    uint8_t unk_0A;
    uint8_t unk_0B;
};
struct __attribute__((packed)) Rdata_00895708 {
    char field_00[19];
    uint8_t unk_13[5];
};
using Rdata_00895770 = NfsCodePtr[19];
struct __attribute__((packed)) Rdata_00895868 {
    NfsCodePtr field_00[39];
    uint8_t unk_9C[4];
};
struct __attribute__((packed)) Rdata_00895A38 {
    NfsCodePtr field_00[35];
    uint8_t unk_8C[4];
};
using Rdata_00895AC8 = NfsCodePtr[19];
struct __attribute__((packed)) Rdata_00895B18 {
    float field_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Rdata_00895C48 {
    NfsCodePtr field_00[19];
    uint8_t unk_4C[4];
};
struct __attribute__((packed)) Rdata_00895DA4 {
    char field_00[22];
    uint8_t unk_16[2];
};
using Rdata_00895DBC = char[28];
struct __attribute__((packed)) Rdata_00895F10 {
    char field_00[14];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_00895F20 {
    char field_00[11];
    uint8_t unk_0B[5];
};
struct __attribute__((packed)) Rdata_00895FCC {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_00895FDC {
    char field_00[31];
    uint8_t unk_1F[1];
};
struct __attribute__((packed)) Rdata_00896038 {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_00896048 {
    NfsCodePtr field_00[19];
    uint8_t unk_4C[4];
};
struct __attribute__((packed)) Rdata_00896098 {
    NfsCodePtr field_00[19];
    uint8_t unk_4C[4];
};
struct __attribute__((packed)) Rdata_008960E8 {
    NfsCodePtr field_00[19];
    uint8_t unk_4C[4];
};
using Rdata_00896138 = NfsCodePtr[19];
using Rdata_00896184 = char[32];
struct __attribute__((packed)) Rdata_008961A4 {
    char field_00[30];
    uint8_t unk_1E[2];
};
using Rdata_008961C4 = char[24];
struct __attribute__((packed)) Rdata_008961DC {
    char field_00[26];
    uint8_t unk_1A[2];
};
struct __attribute__((packed)) Rdata_008961F8 {
    char field_00[38];
    uint8_t unk_26[2];
    uint32_t unk_28[27];
    uint8_t unk_94[20];
    uint32_t unk_A8[6];
    uint8_t unk_C0[8];
    uint32_t unk_C8[5];
    uint8_t unk_DC[116];
    uint32_t unk_150[7];
};
struct __attribute__((packed)) Rdata_008A70DC {
    char field_00[18];
    uint8_t unk_12[2];
    NfsCodePtr field_14[2];
};
extern NFS_COPY_READONLY Rdata_00893368 rdata_00893368 __asm__("rdata_00893368");
extern NFS_COPY_READONLY Rdata_00893384 rdata_00893384 __asm__("rdata_00893384");
extern NFS_COPY_READONLY Rdata_008933E8 rdata_008933E8 __asm__("rdata_008933E8");
extern NFS_COPY_READONLY Rdata_00893400 rdata_00893400 __asm__("rdata_00893400");
extern NFS_COPY_READONLY Rdata_00893424 rdata_00893424 __asm__("rdata_00893424");
extern NFS_COPY_READONLY Rdata_00893440 rdata_00893440 __asm__("rdata_00893440");
extern NFS_COPY_READONLY Rdata_0089345C rdata_0089345C __asm__("rdata_0089345C");
extern NFS_COPY_READONLY Rdata_00893478 rdata_00893478 __asm__("rdata_00893478");
extern NFS_COPY_READONLY Rdata_0089348C rdata_0089348C __asm__("rdata_0089348C");
extern NFS_COPY_READONLY Rdata_008934A0 rdata_008934A0 __asm__("rdata_008934A0");
extern NFS_COPY_READONLY Rdata_008934BC rdata_008934BC __asm__("rdata_008934BC");
extern NFS_COPY_READONLY Rdata_008934C4 rdata_008934C4 __asm__("rdata_008934C4");
extern NFS_COPY_READONLY Rdata_00893508 rdata_00893508 __asm__("rdata_00893508");
extern NFS_COPY_READONLY Rdata_00893518 rdata_00893518 __asm__("rdata_00893518");
extern NFS_COPY_READONLY float rdata_00893540 __asm__("rdata_00893540");
extern NFS_COPY_READONLY uint32_t rdata_0089359C __asm__("rdata_0089359C");
extern NFS_COPY_READONLY uint32_t rdata_008935A0 __asm__("rdata_008935A0");
extern NFS_COPY_READONLY uint32_t rdata_008935A4 __asm__("rdata_008935A4");
extern NFS_COPY_READONLY Rdata_008935A8 rdata_008935A8 __asm__("rdata_008935A8");
extern NFS_COPY_READONLY Rdata_008935F4 rdata_008935F4 __asm__("rdata_008935F4");
extern NFS_COPY_READONLY Rdata_00893610 rdata_00893610 __asm__("rdata_00893610");
extern NFS_COPY_READONLY Rdata_00893634 rdata_00893634 __asm__("rdata_00893634");
extern NFS_COPY_READONLY Rdata_00893650 rdata_00893650 __asm__("rdata_00893650");
extern NFS_COPY_READONLY Rdata_0089366C rdata_0089366C __asm__("rdata_0089366C");
extern NFS_COPY_READONLY Rdata_00893688 rdata_00893688 __asm__("rdata_00893688");
extern NFS_COPY_READONLY Rdata_0089369C rdata_0089369C __asm__("rdata_0089369C");
extern NFS_COPY_READONLY Rdata_008936B0 rdata_008936B0 __asm__("rdata_008936B0");
extern NFS_COPY_READONLY Rdata_008936CC rdata_008936CC __asm__("rdata_008936CC");
extern NFS_COPY_READONLY float rdata_00893714 __asm__("rdata_00893714");
extern NFS_COPY_READONLY Rdata_0089378C rdata_0089378C __asm__("rdata_0089378C");
extern NFS_COPY_READONLY Rdata_0089379C rdata_0089379C __asm__("rdata_0089379C");
extern NFS_COPY_READONLY Rdata_008937AC rdata_008937AC __asm__("rdata_008937AC");
extern NFS_COPY_READONLY Rdata_008937BC rdata_008937BC __asm__("rdata_008937BC");
extern NFS_COPY_READONLY Rdata_008937CC rdata_008937CC __asm__("rdata_008937CC");
extern NFS_COPY_READONLY Rdata_008937DC rdata_008937DC __asm__("rdata_008937DC");
extern NFS_COPY_READONLY Rdata_008937EC rdata_008937EC __asm__("rdata_008937EC");
extern NFS_COPY_READONLY Rdata_008937FC rdata_008937FC __asm__("rdata_008937FC");
extern NFS_COPY_READONLY Rdata_0089380C rdata_0089380C __asm__("rdata_0089380C");
extern NFS_COPY_READONLY Rdata_0089381C rdata_0089381C __asm__("rdata_0089381C");
extern NFS_COPY_READONLY Rdata_0089382C rdata_0089382C __asm__("rdata_0089382C");
extern NFS_COPY_READONLY Rdata_0089383C rdata_0089383C __asm__("rdata_0089383C");
extern NFS_COPY_READONLY Rdata_0089384C rdata_0089384C __asm__("rdata_0089384C");
extern NFS_COPY_READONLY Rdata_0089385C rdata_0089385C __asm__("rdata_0089385C");
extern NFS_COPY_READONLY Rdata_0089386C rdata_0089386C __asm__("rdata_0089386C");
extern NFS_COPY_READONLY Rdata_00893884 rdata_00893884 __asm__("rdata_00893884");
extern NFS_COPY_READONLY Rdata_0089388C rdata_0089388C __asm__("rdata_0089388C");
extern NFS_COPY_READONLY Rdata_008938AC rdata_008938AC __asm__("rdata_008938AC");
extern NFS_COPY_READONLY Rdata_008938CC rdata_008938CC __asm__("rdata_008938CC");
extern NFS_COPY_READONLY Rdata_00893908 rdata_00893908 __asm__("rdata_00893908");
extern NFS_COPY_READONLY Rdata_00893920 rdata_00893920 __asm__("rdata_00893920");
extern NFS_COPY_READONLY Rdata_00893944 rdata_00893944 __asm__("rdata_00893944");
extern NFS_COPY_READONLY Rdata_00893964 rdata_00893964 __asm__("rdata_00893964");
extern NFS_COPY_READONLY Rdata_00893AC8 rdata_00893AC8 __asm__("rdata_00893AC8");
extern NFS_COPY_READONLY Rdata_00893AF4 rdata_00893AF4 __asm__("rdata_00893AF4");
extern NFS_COPY_READONLY Rdata_00893B30 rdata_00893B30 __asm__("rdata_00893B30");
extern NFS_COPY_READONLY Rdata_00893B38 rdata_00893B38 __asm__("rdata_00893B38");
extern NFS_COPY_READONLY Rdata_00893B48 rdata_00893B48 __asm__("rdata_00893B48");
extern NFS_COPY_READONLY Rdata_00895450 rdata_00895450 __asm__("rdata_00895450");
extern NFS_COPY_READONLY Rdata_00895478 rdata_00895478 __asm__("rdata_00895478");
extern NFS_COPY_READONLY Rdata_00895490 rdata_00895490 __asm__("rdata_00895490");
extern NFS_COPY_READONLY Rdata_00895708 rdata_00895708 __asm__("rdata_00895708");
extern NFS_COPY_READONLY Rdata_00895770 rdata_00895770 __asm__("rdata_00895770");
extern NFS_COPY_READONLY Rdata_00895868 rdata_00895868 __asm__("rdata_00895868");
extern NFS_COPY_READONLY Rdata_00895A38 rdata_00895A38 __asm__("rdata_00895A38");
extern NFS_COPY_READONLY Rdata_00895AC8 rdata_00895AC8 __asm__("rdata_00895AC8");
extern NFS_COPY_READONLY Rdata_00895B18 rdata_00895B18 __asm__("rdata_00895B18");
extern NFS_COPY_READONLY Rdata_00895C48 rdata_00895C48 __asm__("rdata_00895C48");
extern NFS_COPY_READONLY Rdata_00895DA4 rdata_00895DA4 __asm__("rdata_00895DA4");
extern NFS_COPY_READONLY Rdata_00895DBC rdata_00895DBC __asm__("rdata_00895DBC");
extern NFS_COPY_READONLY Rdata_00895F10 rdata_00895F10 __asm__("rdata_00895F10");
extern NFS_COPY_READONLY Rdata_00895F20 rdata_00895F20 __asm__("rdata_00895F20");
extern NFS_COPY_READONLY Rdata_00895FCC rdata_00895FCC __asm__("rdata_00895FCC");
extern NFS_COPY_READONLY Rdata_00895FDC rdata_00895FDC __asm__("rdata_00895FDC");
extern NFS_COPY_READONLY Rdata_00896038 rdata_00896038 __asm__("rdata_00896038");
extern NFS_COPY_READONLY Rdata_00896048 rdata_00896048 __asm__("rdata_00896048");
extern NFS_COPY_READONLY Rdata_00896098 rdata_00896098 __asm__("rdata_00896098");
extern NFS_COPY_READONLY Rdata_008960E8 rdata_008960E8 __asm__("rdata_008960E8");
extern NFS_COPY_READONLY Rdata_00896138 rdata_00896138 __asm__("rdata_00896138");
extern NFS_COPY_READONLY Rdata_00896184 rdata_00896184 __asm__("rdata_00896184");
extern NFS_COPY_READONLY Rdata_008961A4 rdata_008961A4 __asm__("rdata_008961A4");
extern NFS_COPY_READONLY Rdata_008961C4 rdata_008961C4 __asm__("rdata_008961C4");
extern NFS_COPY_READONLY Rdata_008961DC rdata_008961DC __asm__("rdata_008961DC");
extern NFS_COPY_READONLY Rdata_008961F8 rdata_008961F8 __asm__("rdata_008961F8");
extern NFS_COPY_READONLY Rdata_008A70DC rdata_008A70DC __asm__("rdata_008A70DC");
extern Data_008EC210 data_008EC210 __asm__("data_008EC210");
extern Data_008EC278 data_008EC278 __asm__("data_008EC278");
extern float data_008EC2A8 __asm__("data_008EC2A8");
extern uint32_t data_008EC2AC __asm__("data_008EC2AC");
extern uint32_t data_008EC2B0 __asm__("data_008EC2B0");
extern uint32_t data_008EC2B4 __asm__("data_008EC2B4");
extern uint32_t data_008EE4DC __asm__("data_008EE4DC");
extern Data_008EE4E8 data_008EE4E8 __asm__("data_008EE4E8");
extern Data_008EE4FA data_008EE4FA __asm__("data_008EE4FA");
extern Data_008EE50A data_008EE50A __asm__("data_008EE50A");
extern Data_008EE51C data_008EE51C __asm__("data_008EE51C");
extern Data_008EE540 data_008EE540 __asm__("data_008EE540");
extern NfsPtr data_0090D9B0 __asm__("data_0090D9B0");
extern Data_0090D9B4 data_0090D9B4 __asm__("data_0090D9B4");
extern Data_0090D9DC data_0090D9DC __asm__("data_0090D9DC");
extern NfsPtr data_0090D9E8 __asm__("data_0090D9E8");
extern Data_0090D9EC data_0090D9EC __asm__("data_0090D9EC");
extern uint32_t data_0090D9F0 __asm__("data_0090D9F0");
extern uint32_t data_0090D9F4 __asm__("data_0090D9F4");
extern uint32_t data_0090D9F8 __asm__("data_0090D9F8");
extern uint32_t data_0090D9FC __asm__("data_0090D9FC");
extern uint32_t data_0090DA00 __asm__("data_0090DA00");
extern uint32_t data_0090DA04 __asm__("data_0090DA04");
extern uint32_t data_0090DA08 __asm__("data_0090DA08");
extern uint32_t data_0090DA0C __asm__("data_0090DA0C");
extern NfsPtr data_0090DA68 __asm__("data_0090DA68");
extern Data_0090DA6C data_0090DA6C __asm__("data_0090DA6C");
extern Data_0090DA74 data_0090DA74 __asm__("data_0090DA74");
extern uint32_t data_0090DA7C __asm__("data_0090DA7C");
extern NfsPtr data_0090DA80 __asm__("data_0090DA80");
extern Data_0090DA84 data_0090DA84 __asm__("data_0090DA84");
extern uint32_t data_0090DA8C __asm__("data_0090DA8C");
extern uint32_t data_0090DA90 __asm__("data_0090DA90");
extern uint32_t data_0090DA94 __asm__("data_0090DA94");
extern Data_0090DA98 data_0090DA98 __asm__("data_0090DA98");
extern float data_0090DAA0 __asm__("data_0090DAA0");
extern uint32_t data_0090DAA4 __asm__("data_0090DAA4");
extern Data_0090DAA8 data_0090DAA8 __asm__("data_0090DAA8");
extern Data_0090DABC data_0090DABC __asm__("data_0090DABC");
extern Data_0090DAE0 data_0090DAE0 __asm__("data_0090DAE0");
extern Data_0090DAF0 data_0090DAF0 __asm__("data_0090DAF0");
extern uint32_t data_0090DAF8 __asm__("data_0090DAF8");
extern Data_0090DB00 data_0090DB00 __asm__("data_0090DB00");
extern Data_0090DB24 data_0090DB24 __asm__("data_0090DB24");
extern Data_0090DCA0 data_0090DCA0 __asm__("data_0090DCA0");
extern uint32_t data_0090DCA8 __asm__("data_0090DCA8");
extern uint32_t data_0090DCAC __asm__("data_0090DCAC");
extern Data_0090DCB0 data_0090DCB0 __asm__("data_0090DCB0");
extern float bss_00911340 __asm__("bss_00911340");
extern float bss_00911344 __asm__("bss_00911344");
extern float bss_00911348 __asm__("bss_00911348");
extern float bss_0091134C __asm__("bss_0091134C");
extern float bss_00911350 __asm__("bss_00911350");
extern float bss_00911354 __asm__("bss_00911354");
extern Bss_00911358 bss_00911358 __asm__("bss_00911358");
extern Bss_00911764 bss_00911764 __asm__("bss_00911764");
extern NfsCodePtr bss_009117DC __asm__("bss_009117DC");
extern NfsCodePtr bss_009117E0 __asm__("bss_009117E0");
extern uint32_t bss_009117E8 __asm__("bss_009117E8");
extern uint32_t bss_009117EC __asm__("bss_009117EC");
extern Bss_00911E90 bss_00911E90 __asm__("bss_00911E90");
extern uint32_t bss_009260D4 __asm__("bss_009260D4");
extern Bss_009260D8 bss_009260D8 __asm__("bss_009260D8");
extern Bss_009B9E6C bss_009B9E6C __asm__("bss_009B9E6C");

// The same objects as bytes, for NFS_AT: an address of the object and
// nothing said of its type, as the address was before it had a name.
// A file names an object one way or the other, never both: two
// declarations of one symbol are two objects to GCC.
namespace raw {
extern unsigned char rdata_00893368[] __asm__("rdata_00893368");
extern unsigned char rdata_00893384[] __asm__("rdata_00893384");
extern unsigned char rdata_008933E8[] __asm__("rdata_008933E8");
extern unsigned char rdata_00893400[] __asm__("rdata_00893400");
extern unsigned char rdata_00893424[] __asm__("rdata_00893424");
extern unsigned char rdata_00893440[] __asm__("rdata_00893440");
extern unsigned char rdata_0089345C[] __asm__("rdata_0089345C");
extern unsigned char rdata_00893478[] __asm__("rdata_00893478");
extern unsigned char rdata_0089348C[] __asm__("rdata_0089348C");
extern unsigned char rdata_008934A0[] __asm__("rdata_008934A0");
extern unsigned char rdata_008934BC[] __asm__("rdata_008934BC");
extern unsigned char rdata_008934C4[] __asm__("rdata_008934C4");
extern unsigned char rdata_00893508[] __asm__("rdata_00893508");
extern unsigned char rdata_00893518[] __asm__("rdata_00893518");
extern unsigned char rdata_00893540[] __asm__("rdata_00893540");
extern unsigned char rdata_0089359C[] __asm__("rdata_0089359C");
extern unsigned char rdata_008935A0[] __asm__("rdata_008935A0");
extern unsigned char rdata_008935A4[] __asm__("rdata_008935A4");
extern unsigned char rdata_008935A8[] __asm__("rdata_008935A8");
extern unsigned char rdata_008935F4[] __asm__("rdata_008935F4");
extern unsigned char rdata_00893610[] __asm__("rdata_00893610");
extern unsigned char rdata_00893634[] __asm__("rdata_00893634");
extern unsigned char rdata_00893650[] __asm__("rdata_00893650");
extern unsigned char rdata_0089366C[] __asm__("rdata_0089366C");
extern unsigned char rdata_00893688[] __asm__("rdata_00893688");
extern unsigned char rdata_0089369C[] __asm__("rdata_0089369C");
extern unsigned char rdata_008936B0[] __asm__("rdata_008936B0");
extern unsigned char rdata_008936CC[] __asm__("rdata_008936CC");
extern unsigned char rdata_00893714[] __asm__("rdata_00893714");
extern unsigned char rdata_0089378C[] __asm__("rdata_0089378C");
extern unsigned char rdata_0089379C[] __asm__("rdata_0089379C");
extern unsigned char rdata_008937AC[] __asm__("rdata_008937AC");
extern unsigned char rdata_008937BC[] __asm__("rdata_008937BC");
extern unsigned char rdata_008937CC[] __asm__("rdata_008937CC");
extern unsigned char rdata_008937DC[] __asm__("rdata_008937DC");
extern unsigned char rdata_008937EC[] __asm__("rdata_008937EC");
extern unsigned char rdata_008937FC[] __asm__("rdata_008937FC");
extern unsigned char rdata_0089380C[] __asm__("rdata_0089380C");
extern unsigned char rdata_0089381C[] __asm__("rdata_0089381C");
extern unsigned char rdata_0089382C[] __asm__("rdata_0089382C");
extern unsigned char rdata_0089383C[] __asm__("rdata_0089383C");
extern unsigned char rdata_0089384C[] __asm__("rdata_0089384C");
extern unsigned char rdata_0089385C[] __asm__("rdata_0089385C");
extern unsigned char rdata_0089386C[] __asm__("rdata_0089386C");
extern unsigned char rdata_00893884[] __asm__("rdata_00893884");
extern unsigned char rdata_0089388C[] __asm__("rdata_0089388C");
extern unsigned char rdata_008938AC[] __asm__("rdata_008938AC");
extern unsigned char rdata_008938CC[] __asm__("rdata_008938CC");
extern unsigned char rdata_00893908[] __asm__("rdata_00893908");
extern unsigned char rdata_00893920[] __asm__("rdata_00893920");
extern unsigned char rdata_00893944[] __asm__("rdata_00893944");
extern unsigned char rdata_00893964[] __asm__("rdata_00893964");
extern unsigned char rdata_00893AC8[] __asm__("rdata_00893AC8");
extern unsigned char rdata_00893AF4[] __asm__("rdata_00893AF4");
extern unsigned char rdata_00893B30[] __asm__("rdata_00893B30");
extern unsigned char rdata_00893B38[] __asm__("rdata_00893B38");
extern unsigned char rdata_00893B48[] __asm__("rdata_00893B48");
extern unsigned char rdata_00895450[] __asm__("rdata_00895450");
extern unsigned char rdata_00895478[] __asm__("rdata_00895478");
extern unsigned char rdata_00895490[] __asm__("rdata_00895490");
extern unsigned char rdata_00895708[] __asm__("rdata_00895708");
extern unsigned char rdata_00895770[] __asm__("rdata_00895770");
extern unsigned char rdata_00895868[] __asm__("rdata_00895868");
extern unsigned char rdata_00895A38[] __asm__("rdata_00895A38");
extern unsigned char rdata_00895AC8[] __asm__("rdata_00895AC8");
extern unsigned char rdata_00895B18[] __asm__("rdata_00895B18");
extern unsigned char rdata_00895C48[] __asm__("rdata_00895C48");
extern unsigned char rdata_00895DA4[] __asm__("rdata_00895DA4");
extern unsigned char rdata_00895DBC[] __asm__("rdata_00895DBC");
extern unsigned char rdata_00895F10[] __asm__("rdata_00895F10");
extern unsigned char rdata_00895F20[] __asm__("rdata_00895F20");
extern unsigned char rdata_00895FCC[] __asm__("rdata_00895FCC");
extern unsigned char rdata_00895FDC[] __asm__("rdata_00895FDC");
extern unsigned char rdata_00896038[] __asm__("rdata_00896038");
extern unsigned char rdata_00896048[] __asm__("rdata_00896048");
extern unsigned char rdata_00896098[] __asm__("rdata_00896098");
extern unsigned char rdata_008960E8[] __asm__("rdata_008960E8");
extern unsigned char rdata_00896138[] __asm__("rdata_00896138");
extern unsigned char rdata_00896184[] __asm__("rdata_00896184");
extern unsigned char rdata_008961A4[] __asm__("rdata_008961A4");
extern unsigned char rdata_008961C4[] __asm__("rdata_008961C4");
extern unsigned char rdata_008961DC[] __asm__("rdata_008961DC");
extern unsigned char rdata_008961F8[] __asm__("rdata_008961F8");
extern unsigned char rdata_008A70DC[] __asm__("rdata_008A70DC");
extern unsigned char data_008EC210[] __asm__("data_008EC210");
extern unsigned char data_008EC278[] __asm__("data_008EC278");
extern unsigned char data_008EC2A8[] __asm__("data_008EC2A8");
extern unsigned char data_008EC2AC[] __asm__("data_008EC2AC");
extern unsigned char data_008EC2B0[] __asm__("data_008EC2B0");
extern unsigned char data_008EC2B4[] __asm__("data_008EC2B4");
extern unsigned char data_008EE4DC[] __asm__("data_008EE4DC");
extern unsigned char data_008EE4E8[] __asm__("data_008EE4E8");
extern unsigned char data_008EE4FA[] __asm__("data_008EE4FA");
extern unsigned char data_008EE50A[] __asm__("data_008EE50A");
extern unsigned char data_008EE51C[] __asm__("data_008EE51C");
extern unsigned char data_008EE540[] __asm__("data_008EE540");
extern unsigned char data_0090D9B0[] __asm__("data_0090D9B0");
extern unsigned char data_0090D9B4[] __asm__("data_0090D9B4");
extern unsigned char data_0090D9DC[] __asm__("data_0090D9DC");
extern unsigned char data_0090D9E8[] __asm__("data_0090D9E8");
extern unsigned char data_0090D9EC[] __asm__("data_0090D9EC");
extern unsigned char data_0090D9F0[] __asm__("data_0090D9F0");
extern unsigned char data_0090D9F4[] __asm__("data_0090D9F4");
extern unsigned char data_0090D9F8[] __asm__("data_0090D9F8");
extern unsigned char data_0090D9FC[] __asm__("data_0090D9FC");
extern unsigned char data_0090DA00[] __asm__("data_0090DA00");
extern unsigned char data_0090DA04[] __asm__("data_0090DA04");
extern unsigned char data_0090DA08[] __asm__("data_0090DA08");
extern unsigned char data_0090DA0C[] __asm__("data_0090DA0C");
extern unsigned char data_0090DA68[] __asm__("data_0090DA68");
extern unsigned char data_0090DA6C[] __asm__("data_0090DA6C");
extern unsigned char data_0090DA74[] __asm__("data_0090DA74");
extern unsigned char data_0090DA7C[] __asm__("data_0090DA7C");
extern unsigned char data_0090DA80[] __asm__("data_0090DA80");
extern unsigned char data_0090DA84[] __asm__("data_0090DA84");
extern unsigned char data_0090DA8C[] __asm__("data_0090DA8C");
extern unsigned char data_0090DA90[] __asm__("data_0090DA90");
extern unsigned char data_0090DA94[] __asm__("data_0090DA94");
extern unsigned char data_0090DA98[] __asm__("data_0090DA98");
extern unsigned char data_0090DAA0[] __asm__("data_0090DAA0");
extern unsigned char data_0090DAA4[] __asm__("data_0090DAA4");
extern unsigned char data_0090DAA8[] __asm__("data_0090DAA8");
extern unsigned char data_0090DABC[] __asm__("data_0090DABC");
extern unsigned char data_0090DAE0[] __asm__("data_0090DAE0");
extern unsigned char data_0090DAF0[] __asm__("data_0090DAF0");
extern unsigned char data_0090DAF8[] __asm__("data_0090DAF8");
extern unsigned char data_0090DB00[] __asm__("data_0090DB00");
extern unsigned char data_0090DB24[] __asm__("data_0090DB24");
extern unsigned char data_0090DCA0[] __asm__("data_0090DCA0");
extern unsigned char data_0090DCA8[] __asm__("data_0090DCA8");
extern unsigned char data_0090DCAC[] __asm__("data_0090DCAC");
extern unsigned char data_0090DCB0[] __asm__("data_0090DCB0");
extern unsigned char bss_00911340[] __asm__("bss_00911340");
extern unsigned char bss_00911344[] __asm__("bss_00911344");
extern unsigned char bss_00911348[] __asm__("bss_00911348");
extern unsigned char bss_0091134C[] __asm__("bss_0091134C");
extern unsigned char bss_00911350[] __asm__("bss_00911350");
extern unsigned char bss_00911354[] __asm__("bss_00911354");
extern unsigned char bss_00911358[] __asm__("bss_00911358");
extern unsigned char bss_00911764[] __asm__("bss_00911764");
extern unsigned char bss_009117DC[] __asm__("bss_009117DC");
extern unsigned char bss_009117E0[] __asm__("bss_009117E0");
extern unsigned char bss_009117E8[] __asm__("bss_009117E8");
extern unsigned char bss_009117EC[] __asm__("bss_009117EC");
extern unsigned char bss_00911E90[] __asm__("bss_00911E90");
extern unsigned char bss_009260D4[] __asm__("bss_009260D4");
extern unsigned char bss_009260D8[] __asm__("bss_009260D8");
extern unsigned char bss_009B9E6C[] __asm__("bss_009B9E6C");
}  // namespace raw

// The original's address of each label: the label is the address.
namespace at {
inline constexpr unsigned rdata_00893368 = 0x00893368u;
inline constexpr unsigned rdata_00893384 = 0x00893384u;
inline constexpr unsigned rdata_008933E8 = 0x008933E8u;
inline constexpr unsigned rdata_00893400 = 0x00893400u;
inline constexpr unsigned rdata_00893424 = 0x00893424u;
inline constexpr unsigned rdata_00893440 = 0x00893440u;
inline constexpr unsigned rdata_0089345C = 0x0089345Cu;
inline constexpr unsigned rdata_00893478 = 0x00893478u;
inline constexpr unsigned rdata_0089348C = 0x0089348Cu;
inline constexpr unsigned rdata_008934A0 = 0x008934A0u;
inline constexpr unsigned rdata_008934BC = 0x008934BCu;
inline constexpr unsigned rdata_008934C4 = 0x008934C4u;
inline constexpr unsigned rdata_00893508 = 0x00893508u;
inline constexpr unsigned rdata_00893518 = 0x00893518u;
inline constexpr unsigned rdata_00893540 = 0x00893540u;
inline constexpr unsigned rdata_0089359C = 0x0089359Cu;
inline constexpr unsigned rdata_008935A0 = 0x008935A0u;
inline constexpr unsigned rdata_008935A4 = 0x008935A4u;
inline constexpr unsigned rdata_008935A8 = 0x008935A8u;
inline constexpr unsigned rdata_008935F4 = 0x008935F4u;
inline constexpr unsigned rdata_00893610 = 0x00893610u;
inline constexpr unsigned rdata_00893634 = 0x00893634u;
inline constexpr unsigned rdata_00893650 = 0x00893650u;
inline constexpr unsigned rdata_0089366C = 0x0089366Cu;
inline constexpr unsigned rdata_00893688 = 0x00893688u;
inline constexpr unsigned rdata_0089369C = 0x0089369Cu;
inline constexpr unsigned rdata_008936B0 = 0x008936B0u;
inline constexpr unsigned rdata_008936CC = 0x008936CCu;
inline constexpr unsigned rdata_00893714 = 0x00893714u;
inline constexpr unsigned rdata_0089378C = 0x0089378Cu;
inline constexpr unsigned rdata_0089379C = 0x0089379Cu;
inline constexpr unsigned rdata_008937AC = 0x008937ACu;
inline constexpr unsigned rdata_008937BC = 0x008937BCu;
inline constexpr unsigned rdata_008937CC = 0x008937CCu;
inline constexpr unsigned rdata_008937DC = 0x008937DCu;
inline constexpr unsigned rdata_008937EC = 0x008937ECu;
inline constexpr unsigned rdata_008937FC = 0x008937FCu;
inline constexpr unsigned rdata_0089380C = 0x0089380Cu;
inline constexpr unsigned rdata_0089381C = 0x0089381Cu;
inline constexpr unsigned rdata_0089382C = 0x0089382Cu;
inline constexpr unsigned rdata_0089383C = 0x0089383Cu;
inline constexpr unsigned rdata_0089384C = 0x0089384Cu;
inline constexpr unsigned rdata_0089385C = 0x0089385Cu;
inline constexpr unsigned rdata_0089386C = 0x0089386Cu;
inline constexpr unsigned rdata_00893884 = 0x00893884u;
inline constexpr unsigned rdata_0089388C = 0x0089388Cu;
inline constexpr unsigned rdata_008938AC = 0x008938ACu;
inline constexpr unsigned rdata_008938CC = 0x008938CCu;
inline constexpr unsigned rdata_00893908 = 0x00893908u;
inline constexpr unsigned rdata_00893920 = 0x00893920u;
inline constexpr unsigned rdata_00893944 = 0x00893944u;
inline constexpr unsigned rdata_00893964 = 0x00893964u;
inline constexpr unsigned rdata_00893AC8 = 0x00893AC8u;
inline constexpr unsigned rdata_00893AF4 = 0x00893AF4u;
inline constexpr unsigned rdata_00893B30 = 0x00893B30u;
inline constexpr unsigned rdata_00893B38 = 0x00893B38u;
inline constexpr unsigned rdata_00893B48 = 0x00893B48u;
inline constexpr unsigned rdata_00895450 = 0x00895450u;
inline constexpr unsigned rdata_00895478 = 0x00895478u;
inline constexpr unsigned rdata_00895490 = 0x00895490u;
inline constexpr unsigned rdata_00895708 = 0x00895708u;
inline constexpr unsigned rdata_00895770 = 0x00895770u;
inline constexpr unsigned rdata_00895868 = 0x00895868u;
inline constexpr unsigned rdata_00895A38 = 0x00895A38u;
inline constexpr unsigned rdata_00895AC8 = 0x00895AC8u;
inline constexpr unsigned rdata_00895B18 = 0x00895B18u;
inline constexpr unsigned rdata_00895C48 = 0x00895C48u;
inline constexpr unsigned rdata_00895DA4 = 0x00895DA4u;
inline constexpr unsigned rdata_00895DBC = 0x00895DBCu;
inline constexpr unsigned rdata_00895F10 = 0x00895F10u;
inline constexpr unsigned rdata_00895F20 = 0x00895F20u;
inline constexpr unsigned rdata_00895FCC = 0x00895FCCu;
inline constexpr unsigned rdata_00895FDC = 0x00895FDCu;
inline constexpr unsigned rdata_00896038 = 0x00896038u;
inline constexpr unsigned rdata_00896048 = 0x00896048u;
inline constexpr unsigned rdata_00896098 = 0x00896098u;
inline constexpr unsigned rdata_008960E8 = 0x008960E8u;
inline constexpr unsigned rdata_00896138 = 0x00896138u;
inline constexpr unsigned rdata_00896184 = 0x00896184u;
inline constexpr unsigned rdata_008961A4 = 0x008961A4u;
inline constexpr unsigned rdata_008961C4 = 0x008961C4u;
inline constexpr unsigned rdata_008961DC = 0x008961DCu;
inline constexpr unsigned rdata_008961F8 = 0x008961F8u;
inline constexpr unsigned rdata_008A70DC = 0x008A70DCu;
inline constexpr unsigned data_008EC210 = 0x008EC210u;
inline constexpr unsigned data_008EC278 = 0x008EC278u;
inline constexpr unsigned data_008EC2A8 = 0x008EC2A8u;
inline constexpr unsigned data_008EC2AC = 0x008EC2ACu;
inline constexpr unsigned data_008EC2B0 = 0x008EC2B0u;
inline constexpr unsigned data_008EC2B4 = 0x008EC2B4u;
inline constexpr unsigned data_008EE4DC = 0x008EE4DCu;
inline constexpr unsigned data_008EE4E8 = 0x008EE4E8u;
inline constexpr unsigned data_008EE4FA = 0x008EE4FAu;
inline constexpr unsigned data_008EE50A = 0x008EE50Au;
inline constexpr unsigned data_008EE51C = 0x008EE51Cu;
inline constexpr unsigned data_008EE540 = 0x008EE540u;
inline constexpr unsigned data_0090D9B0 = 0x0090D9B0u;
inline constexpr unsigned data_0090D9B4 = 0x0090D9B4u;
inline constexpr unsigned data_0090D9DC = 0x0090D9DCu;
inline constexpr unsigned data_0090D9E8 = 0x0090D9E8u;
inline constexpr unsigned data_0090D9EC = 0x0090D9ECu;
inline constexpr unsigned data_0090D9F0 = 0x0090D9F0u;
inline constexpr unsigned data_0090D9F4 = 0x0090D9F4u;
inline constexpr unsigned data_0090D9F8 = 0x0090D9F8u;
inline constexpr unsigned data_0090D9FC = 0x0090D9FCu;
inline constexpr unsigned data_0090DA00 = 0x0090DA00u;
inline constexpr unsigned data_0090DA04 = 0x0090DA04u;
inline constexpr unsigned data_0090DA08 = 0x0090DA08u;
inline constexpr unsigned data_0090DA0C = 0x0090DA0Cu;
inline constexpr unsigned data_0090DA68 = 0x0090DA68u;
inline constexpr unsigned data_0090DA6C = 0x0090DA6Cu;
inline constexpr unsigned data_0090DA74 = 0x0090DA74u;
inline constexpr unsigned data_0090DA7C = 0x0090DA7Cu;
inline constexpr unsigned data_0090DA80 = 0x0090DA80u;
inline constexpr unsigned data_0090DA84 = 0x0090DA84u;
inline constexpr unsigned data_0090DA8C = 0x0090DA8Cu;
inline constexpr unsigned data_0090DA90 = 0x0090DA90u;
inline constexpr unsigned data_0090DA94 = 0x0090DA94u;
inline constexpr unsigned data_0090DA98 = 0x0090DA98u;
inline constexpr unsigned data_0090DAA0 = 0x0090DAA0u;
inline constexpr unsigned data_0090DAA4 = 0x0090DAA4u;
inline constexpr unsigned data_0090DAA8 = 0x0090DAA8u;
inline constexpr unsigned data_0090DABC = 0x0090DABCu;
inline constexpr unsigned data_0090DAE0 = 0x0090DAE0u;
inline constexpr unsigned data_0090DAF0 = 0x0090DAF0u;
inline constexpr unsigned data_0090DAF8 = 0x0090DAF8u;
inline constexpr unsigned data_0090DB00 = 0x0090DB00u;
inline constexpr unsigned data_0090DB24 = 0x0090DB24u;
inline constexpr unsigned data_0090DCA0 = 0x0090DCA0u;
inline constexpr unsigned data_0090DCA8 = 0x0090DCA8u;
inline constexpr unsigned data_0090DCAC = 0x0090DCACu;
inline constexpr unsigned data_0090DCB0 = 0x0090DCB0u;
inline constexpr unsigned bss_00911340 = 0x00911340u;
inline constexpr unsigned bss_00911344 = 0x00911344u;
inline constexpr unsigned bss_00911348 = 0x00911348u;
inline constexpr unsigned bss_0091134C = 0x0091134Cu;
inline constexpr unsigned bss_00911350 = 0x00911350u;
inline constexpr unsigned bss_00911354 = 0x00911354u;
inline constexpr unsigned bss_00911358 = 0x00911358u;
inline constexpr unsigned bss_00911764 = 0x00911764u;
inline constexpr unsigned bss_009117DC = 0x009117DCu;
inline constexpr unsigned bss_009117E0 = 0x009117E0u;
inline constexpr unsigned bss_009117E8 = 0x009117E8u;
inline constexpr unsigned bss_009117EC = 0x009117ECu;
inline constexpr unsigned bss_00911E90 = 0x00911E90u;
inline constexpr unsigned bss_009260D4 = 0x009260D4u;
inline constexpr unsigned bss_009260D8 = 0x009260D8u;
inline constexpr unsigned bss_009B9E6C = 0x009B9E6Cu;
}  // namespace at

}  // namespace nfs::copy
