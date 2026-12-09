// The objects of the copy of the original's data owned by `message`, by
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
// The original NaN word marks a sequencer duration with no valid step.
extern float sequencerNoStepDuration __asm__("sequencerNoStepDuration");
// 0x008D6B30: one native unwind entry, followed by FuncInfo at +8.
struct __attribute__((packed)) Rdata_008D6B30 {
    struct __attribute__((packed)) UnwindEntry {
        int32_t next_state;
        NfsCodePtr action;
    } unwind[1];
    uint32_t magic;
    int32_t max_state;
    NfsPtr unwind_map;
    uint32_t try_count;
    NfsPtr try_map;
    uint32_t ip_count;
    NfsPtr ip_map;
};
static_assert(sizeof(Rdata_008D6B30) == 36);
static_assert(offsetof(Rdata_008D6B30, magic) == 8);
static_assert(offsetof(Rdata_008D6B30, unwind_map) == 16);
extern NFS_COPY_READONLY Rdata_008D6B30 NFS_COPY_NAME(rdata_008D6B30);

// 0x008D6B80: one native unwind entry, followed by FuncInfo at +8.
struct __attribute__((packed)) Rdata_008D6B80 {
    struct __attribute__((packed)) UnwindEntry {
        int32_t next_state;
        NfsCodePtr action;
    } unwind[1];
    uint32_t magic;
    int32_t max_state;
    NfsPtr unwind_map;
    uint32_t try_count;
    NfsPtr try_map;
    uint32_t ip_count;
    NfsPtr ip_map;
};
static_assert(sizeof(Rdata_008D6B80) == 36);
static_assert(offsetof(Rdata_008D6B80, magic) == 8);
static_assert(offsetof(Rdata_008D6B80, unwind_map) == 16);
extern NFS_COPY_READONLY Rdata_008D6B80 NFS_COPY_NAME(rdata_008D6B80);

// 0x008D6BA4: one native unwind entry, followed by FuncInfo at +8.
struct __attribute__((packed)) Rdata_008D6BA4 {
    struct __attribute__((packed)) UnwindEntry {
        int32_t next_state;
        NfsCodePtr action;
    } unwind[1];
    uint32_t magic;
    int32_t max_state;
    NfsPtr unwind_map;
    uint32_t try_count;
    NfsPtr try_map;
    uint32_t ip_count;
    NfsPtr ip_map;
};
static_assert(sizeof(Rdata_008D6BA4) == 36);
static_assert(offsetof(Rdata_008D6BA4, magic) == 8);
static_assert(offsetof(Rdata_008D6BA4, unwind_map) == 16);
extern NFS_COPY_READONLY Rdata_008D6BA4 NFS_COPY_NAME(rdata_008D6BA4);

struct __attribute__((packed)) Bss_00913BF0 {
    uint32_t field_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_00914AA4 {
    uint32_t field_00;
    uint8_t unk_04[12];
};
struct __attribute__((packed)) Bss_00915FF8 {
    uint32_t unk_00;
    uint8_t unk_04[12];
};
struct __attribute__((packed)) Bss_0091DC74 {
    uint32_t field_00;
    uint8_t unk_04[8];
};
struct __attribute__((packed)) Bss_0091DC84 {
    uint32_t field_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_0091DCA0 {
    uint32_t field_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_0091DD8A {
    uint8_t unk_00;
    uint8_t unk_01[1];
};
struct __attribute__((packed)) Group_0091DD88 {
    uint8_t bss_0091DD88;
    uint8_t bss_0091DD89;
    Bss_0091DD8A bss_0091DD8A;
};
struct __attribute__((packed)) Bss_0091DDC0 {
    uint32_t unk_00;
    NfsPtr field_04;
    NfsPtr field_08;
    uint32_t unk_0C;
};
struct __attribute__((packed)) Bss_0091E030 {
    uint32_t field_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_0091E104 {
    uint32_t field_00;
    uint8_t unk_04[24];
};
struct __attribute__((packed)) Bss_0091E12C {
    uint32_t field_00;
    uint8_t unk_04[16];
};
struct __attribute__((packed)) Bss_009203A0 {
    uint8_t unk_00;
    uint8_t unk_01[3];
};
// 0x005D2AC0 stores the count; 0x005D05A0 reads it signed.
struct __attribute__((packed)) Bss_009203C8 {
    int32_t count;
    NfsPtr field_04;
    NfsPtr field_08;
    NfsPtr field_0C;
};
static_assert(offsetof(Bss_009203C8, count) == 0x0);
static_assert(sizeof(Bss_009203C8) == 0x10);
struct __attribute__((packed)) Bss_0092049C {
    uint32_t field_00;
    uint8_t unk_04[8];
};
struct __attribute__((packed)) Bss_009204AC {
    uint8_t unk_00;
    uint8_t unk_01[3];
};
struct __attribute__((packed)) Bss_009204B4 {
    uint8_t unk_00;
    uint8_t unk_01[7];
};
struct __attribute__((packed)) Bss_009204C0 {
    uint32_t field_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_009204CC {
    uint32_t field_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_009204D8 {
    uint32_t field_00;
    uint8_t unk_04[32];
};
struct __attribute__((packed)) Bss_00920500 {
    uint32_t field_00;
    uint8_t unk_04[28];
};
struct __attribute__((packed)) Bss_0092052C {
    uint32_t field_00;
    uint8_t unk_04[24];
};
struct __attribute__((packed)) Bss_0092054C {
    uint32_t field_00;
    uint8_t unk_04[28];
};
struct __attribute__((packed)) Bss_00920578 {
    uint32_t field_00;
    uint8_t unk_04[16];
};
struct __attribute__((packed)) Bss_00920590 {
    uint32_t field_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_009205A4 {
    uint32_t field_00;
    uint8_t unk_04[12];
};
struct __attribute__((packed)) Bss_00920DE4 {
    uint32_t field_00;
    NfsPtr field_04;
    uint32_t unk_08[15];
};
struct __attribute__((packed)) Bss_00920E34 {
    uint8_t unk_00;
    uint8_t unk_01[3];
};
struct __attribute__((packed)) Data_008F61C8 {
    NfsCodePtr field_00;
    uint32_t unk_04;
};
struct __attribute__((packed)) Data_008F6450 {
    NfsCodePtr field_00;
    uint32_t unk_04;
};
using Data_008F66D0 = NfsCodePtr[4];
struct __attribute__((packed)) Data_008F6728_Row {
    uint32_t id;
    NfsPtr string;
};
struct __attribute__((packed)) Data_008F6728 {
    Data_008F6728_Row rows[139];
};
static_assert(offsetof(Data_008F6728_Row, id) == 0x00);
static_assert(offsetof(Data_008F6728_Row, string) == 0x04);
static_assert(sizeof(Data_008F6728_Row) == 0x08);
static_assert(offsetof(Data_008F6728, rows) == 0x00);
static_assert(sizeof(Data_008F6728) == 0x458);
struct __attribute__((packed)) Data_008F7DCC {
    uint32_t unk_00;
    uint32_t unk_04;
};
struct __attribute__((packed)) Data_00901AD0 {
    uint32_t unk_00;
    uint32_t unk_04[3];
};
struct __attribute__((packed)) Rdata_00890BE0 {
    char field_00[14];
    uint8_t unk_0E[2];
};
using Rdata_00890C24 = char[12];
struct __attribute__((packed)) Rdata_00890C30 {
    char field_00[21];
    uint8_t unk_15[3];
};
using Rdata_00890C48 = char[16];
struct __attribute__((packed)) Rdata_00890C58 {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_00890C6C {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_00890C80 {
    char field_00[14];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_00890C90 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_00890C9C {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_00890CB0 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_00890CC0 {
    char field_00[19];
    uint8_t unk_13[1];
};
using Rdata_00890D98 = char[12];
struct __attribute__((packed)) Rdata_00890E0C {
    float field_00;
    char field_04[21];
    uint8_t unk_19[3];
};
using Rdata_00891228 = char[8];
struct __attribute__((packed)) Rdata_00892EA0 {
    char field_00[22];
    uint8_t unk_16[2];
};
struct __attribute__((packed)) Rdata_00892EB8 {
    char field_00[18];
    uint8_t unk_12[2];
};
using Rdata_00892ECC = char[12];
struct __attribute__((packed)) Rdata_00892ED8 {
    float field_00;
    char field_04[10];
    uint8_t unk_0E[2];
};
using Rdata_00892EE8 = char[8];
struct __attribute__((packed)) Rdata_00894AF8 {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_00894B0C {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_00894B2C {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_00895FFC {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_00896008 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_00896018 {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_00896024 {
    char field_00[11];
    uint8_t unk_0B;
};
struct __attribute__((packed)) Rdata_00896030 {
    char field_00[7];
    uint8_t unk_07;
};
struct __attribute__((packed)) Rdata_00896814 {
    char field_00[17];
    uint8_t unk_11[3];
};
using Rdata_00896BC4 = char[24];
struct __attribute__((packed)) Rdata_00896BDC {
    char field_00[15];
    uint8_t unk_0F[5];
};
using Rdata_00896DA8 = char[16];
struct __attribute__((packed)) Rdata_008983D4 {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_0089B110 {
    char field_00[21];
    uint8_t unk_15[3];
};
struct __attribute__((packed)) Rdata_0089B174 {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_008A0664 {
    char field_00[19];
    uint8_t unk_13[1];
};
using Rdata_008A0688 = char[24];
struct __attribute__((packed)) Rdata_008A06A0 {
    char field_00[25];
    uint8_t unk_19[3];
};
struct __attribute__((packed)) Rdata_008A06BC {
    char field_00[21];
    uint8_t unk_15[3];
};
struct __attribute__((packed)) Rdata_008A34C0 {
    float field_00;
    NfsCodePtr field_04[3];
};
using Rdata_008A381C = NfsCodePtr[10];
struct __attribute__((packed)) Rdata_008A3844 {
    char field_00[14];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_008A3854 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_008A3864 {
    char field_00[15];
    uint8_t unk_0F[1];
};
using Rdata_008A3880 = char[12];
struct __attribute__((packed)) Rdata_008A388C {
    char field_00[11];
    uint8_t unk_0B[1];
};
using Rdata_008A3898 = char[16];
struct __attribute__((packed)) Rdata_008A38A8 {
    char field_00[23];
    uint8_t unk_17[1];
};
struct __attribute__((packed)) Rdata_008A38C0 {
    char field_00[23];
    uint8_t unk_17[1];
};
struct __attribute__((packed)) Rdata_008A38D8 {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_008A393C {
    char field_00[25];
    uint8_t unk_19[3];
};
struct __attribute__((packed)) Rdata_008A3958 {
    char field_00[18];
    uint8_t unk_12[2];
};
struct __attribute__((packed)) Rdata_008A396C {
    char field_00[13];
    uint8_t unk_0D[3];
};
using Rdata_008A3990 = char[24];
struct __attribute__((packed)) Rdata_008A3D30 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_008A3D40 {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_008A3D54 {
    char field_00[21];
    uint8_t unk_15[3];
};
struct __attribute__((packed)) Rdata_008A3D6C {
    char field_00[18];
    uint8_t unk_12[2];
};
struct __attribute__((packed)) Rdata_008A3D80 {
    char field_00[23];
    uint8_t unk_17[1];
};
using Rdata_008A3D98 = char[16];
struct __attribute__((packed)) Rdata_008A569C {
    uint32_t unk_00[5];
    uint8_t unk_14[2];
};
struct __attribute__((packed)) Rdata_008A56B2 {
    char field_00[9];
    uint8_t unk_09[1];
};
struct __attribute__((packed)) Group_008A569C {
    Rdata_008A569C rdata_008A569C;
    Rdata_008A56B2 rdata_008A56B2;
};
struct __attribute__((packed)) Rdata_008A5AA8 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_008A5AB8 {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_008A5ACC {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_008A5ADC {
    char field_00[23];
    uint8_t unk_17[1];
};
using Rdata_008A5AF4 = char[28];
using Rdata_008A5B10 = char[28];
struct __attribute__((packed)) Rdata_008A5B2C {
    char field_00[23];
    uint8_t unk_17[1];
};
struct __attribute__((packed)) Rdata_008A5B44 {
    char field_00[21];
    uint8_t unk_15[3];
};
using Rdata_008A5B5C = char[24];
struct __attribute__((packed)) Rdata_008A5B74 {
    char field_00[23];
    uint8_t unk_17[1];
};
using Rdata_008A5B8C = char[24];
using Rdata_008A5BA4 = char[24];
using Rdata_008A5BBC = char[24];
using Rdata_008A5BD4 = char[24];
struct __attribute__((packed)) Rdata_008A5BEC {
    char field_00[23];
    uint8_t unk_17[1];
};
struct __attribute__((packed)) Rdata_008A5C04 {
    char field_00[22];
    uint8_t unk_16[2];
};
struct __attribute__((packed)) Rdata_008A5C1C {
    char field_00[23];
    uint8_t unk_17[1];
};
struct __attribute__((packed)) Rdata_008A5C34 {
    char field_00[22];
    uint8_t unk_16[2];
};
using Rdata_008A5C4C = char[28];
struct __attribute__((packed)) Rdata_008A5C68 {
    char field_00[27];
    uint8_t unk_1B[1];
};
struct __attribute__((packed)) Rdata_008A5C84 {
    char field_00[27];
    uint8_t unk_1B[1];
};
struct __attribute__((packed)) Rdata_008A5CA0 {
    char field_00[25];
    uint8_t unk_19[3];
};
struct __attribute__((packed)) Rdata_008A5CBC {
    char field_00[22];
    uint8_t unk_16[2];
};
using Rdata_008A5CD4 = char[20];
struct __attribute__((packed)) Rdata_008A5CE8 {
    char field_00[21];
    uint8_t unk_15[3];
};
using Rdata_008A5D00 = char[20];
using Rdata_008A5D14 = char[24];
struct __attribute__((packed)) Rdata_008A5D2C {
    char field_00[23];
    uint8_t unk_17[1];
};
struct __attribute__((packed)) Rdata_008A5D44 {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_008A5D58 {
    char field_00[18];
    uint8_t unk_12[2];
};
struct __attribute__((packed)) Rdata_008A5D6C {
    char field_00[22];
    uint8_t unk_16[2];
};
struct __attribute__((packed)) Rdata_008A5D84 {
    char field_00[21];
    uint8_t unk_15[3];
};
struct __attribute__((packed)) Rdata_008A5D9C {
    char field_00[23];
    uint8_t unk_17[1];
};
struct __attribute__((packed)) Rdata_008A5DB4 {
    char field_00[23];
    uint8_t unk_17[1];
};
struct __attribute__((packed)) Rdata_008A5DCC {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_008A5DE0 {
    char field_00[18];
    uint8_t unk_12[2];
};
using Rdata_008A5DF4 = char[16];
struct __attribute__((packed)) Rdata_008A5E04 {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_008A5E18 {
    char field_00[17];
    uint8_t unk_11[3];
};
using Rdata_008A5E2C = char[16];
struct __attribute__((packed)) Rdata_008A5E3C {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_008A5E4C {
    char field_00[14];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_008A5E5C {
    char field_00[17];
    uint8_t unk_11[3];
};
using Rdata_008A5E70 = char[28];
struct __attribute__((packed)) Rdata_008A5E8C {
    char field_00[21];
    uint8_t unk_15[3];
};
struct __attribute__((packed)) Rdata_008A5EA4 {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_008A5EB4 {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_008A5EC4 {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_008A5ED4 {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_008A5EE4 {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_008A5EF4 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_008A5F04 {
    char field_00[21];
    uint8_t unk_15[3];
};
using Rdata_008A5F1C = char[20];
using Rdata_008A5F30 = char[16];
struct __attribute__((packed)) Rdata_008A5F40 {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_008A5F50 {
    char field_00[21];
    uint8_t unk_15[3];
};
using Rdata_008A5F68 = char[20];
struct __attribute__((packed)) Rdata_008A5F7C {
    char field_00[30];
    uint8_t unk_1E[2];
};
using Rdata_008A5F9C = char[28];
struct __attribute__((packed)) Rdata_008A5FB8 {
    char field_00[27];
    uint8_t unk_1B[1];
};
struct __attribute__((packed)) Rdata_008A5FD4 {
    char field_00[23];
    uint8_t unk_17[1];
};
using Rdata_008A5FEC = char[20];
struct __attribute__((packed)) Rdata_008A6000 {
    char field_00[26];
    uint8_t unk_1A[2];
};
struct __attribute__((packed)) Rdata_008A601C {
    char field_00[21];
    uint8_t unk_15[3];
};
using Rdata_008A6034 = char[20];
using Rdata_008A6048 = char[24];
struct __attribute__((packed)) Rdata_008A6060 {
    char field_00[18];
    uint8_t unk_12[2];
};
struct __attribute__((packed)) Rdata_008A6074 {
    char field_00[25];
    uint8_t unk_19[3];
};
using Rdata_008A6090 = char[24];
using Rdata_008A60A8 = char[24];
struct __attribute__((packed)) Rdata_008A60C0 {
    char field_00[22];
    uint8_t unk_16[2];
};
struct __attribute__((packed)) Rdata_008A60D8 {
    char field_00[23];
    uint8_t unk_17[1];
};
struct __attribute__((packed)) Rdata_008A60F0 {
    char field_00[22];
    uint8_t unk_16[2];
};
struct __attribute__((packed)) Rdata_008A6108 {
    char field_00[22];
    uint8_t unk_16[2];
};
using Rdata_008A6120 = char[20];
using Rdata_008A6134 = char[24];
struct __attribute__((packed)) Rdata_008A614C {
    char field_00[27];
    uint8_t unk_1B[1];
};
struct __attribute__((packed)) Rdata_008A6168 {
    char field_00[25];
    uint8_t unk_19[3];
};
using Rdata_008A6184 = char[24];
struct __attribute__((packed)) Rdata_008A619C {
    char field_00[22];
    uint8_t unk_16[2];
};
struct __attribute__((packed)) Rdata_008A61B4 {
    char field_00[25];
    uint8_t unk_19[3];
};
struct __attribute__((packed)) Rdata_008A61D0 {
    char field_00[23];
    uint8_t unk_17[1];
};
struct __attribute__((packed)) Rdata_008A61E8 {
    char field_00[22];
    uint8_t unk_16[2];
};
struct __attribute__((packed)) Rdata_008A6200 {
    char field_00[22];
    uint8_t unk_16[2];
};
using Rdata_008A6218 = char[20];
struct __attribute__((packed)) Rdata_008A622C {
    char field_00[22];
    uint8_t unk_16[2];
};
using Rdata_008A62D8 = char[24];
using Rdata_008A62F0 = char[24];
struct __attribute__((packed)) Rdata_008A6308 {
    char field_00[23];
    uint8_t unk_17[1];
};
struct __attribute__((packed)) Rdata_008A6320 {
    char field_00[23];
    uint8_t unk_17[1];
};
struct __attribute__((packed)) Rdata_008A6338 {
    char field_00[23];
    uint8_t unk_17[1];
};
struct __attribute__((packed)) Rdata_008A6350 {
    char field_00[23];
    uint8_t unk_17[1];
};
struct __attribute__((packed)) Rdata_008A6368 {
    char field_00[23];
    uint8_t unk_17[1];
};
struct __attribute__((packed)) Rdata_008A6380 {
    char field_00[23];
    uint8_t unk_17[1];
};
struct __attribute__((packed)) Rdata_008A6398 {
    char field_00[21];
    uint8_t unk_15[3];
};
struct __attribute__((packed)) Rdata_008A63B0 {
    char field_00[26];
    uint8_t unk_1A[2];
};
struct __attribute__((packed)) Rdata_008A63CC {
    char field_00[22];
    uint8_t unk_16[2];
};
struct __attribute__((packed)) Rdata_008A63E4 {
    char field_00[22];
    uint8_t unk_16[2];
};
struct __attribute__((packed)) Rdata_008A63FC {
    char field_00[22];
    uint8_t unk_16[2];
};
struct __attribute__((packed)) Rdata_008A6414 {
    char field_00[21];
    uint8_t unk_15[3];
};
struct __attribute__((packed)) Rdata_008A642C {
    char field_00[21];
    uint8_t unk_15[3];
};
struct __attribute__((packed)) Rdata_008A6444 {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_008A6458 {
    char field_00[21];
    uint8_t unk_15[3];
};
using Rdata_008A6470 = char[20];
using Rdata_008A6484 = char[20];
struct __attribute__((packed)) Rdata_008A6498 {
    char field_00[18];
    uint8_t unk_12[2];
};
struct __attribute__((packed)) Rdata_008A64AC {
    char field_00[22];
    uint8_t unk_16[2];
};
struct __attribute__((packed)) Rdata_008A64C4 {
    char field_00[22];
    uint8_t unk_16[2];
};
using Rdata_008A64DC = char[24];
struct __attribute__((packed)) Rdata_008A64F4 {
    char field_00[19];
    uint8_t unk_13[1];
};
using Rdata_008A6508 = char[20];
struct __attribute__((packed)) Rdata_008A651C {
    char field_00[23];
    uint8_t unk_17[1];
};
struct __attribute__((packed)) Rdata_008A6534 {
    char field_00[23];
    uint8_t unk_17[1];
};
struct __attribute__((packed)) Rdata_008A654C {
    char field_00[23];
    uint8_t unk_17[1];
};
struct __attribute__((packed)) Rdata_008A6564 {
    char field_00[23];
    uint8_t unk_17[1];
};
using Rdata_008A657C = char[16];
using Rdata_008A658C = char[16];
struct __attribute__((packed)) Rdata_008A659C {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_008A65B0 {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_008A65C4 {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_008A65D4 {
    char field_00[21];
    uint8_t unk_15[3];
};
struct __attribute__((packed)) Rdata_008A65EC {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_008A6600 {
    char field_00[23];
    uint8_t unk_17[1];
};
struct __attribute__((packed)) Rdata_008A6618 {
    char field_00[21];
    uint8_t unk_15[3];
};
struct __attribute__((packed)) Rdata_008A6630 {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_008A6644 {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_008A6654 {
    char field_00[21];
    uint8_t unk_15[3];
};
using Rdata_008A666C = char[20];
struct __attribute__((packed)) Rdata_008A6680 {
    char field_00[22];
    uint8_t unk_16[2];
};
struct __attribute__((packed)) Rdata_008A6698 {
    char field_00[21];
    uint8_t unk_15[3];
};
using Rdata_008A66B0 = char[12];
struct __attribute__((packed)) Rdata_008A6708 {
    char field_00[9];
    uint8_t unk_09[3];
    NfsCodePtr field_0C[2];
};
struct __attribute__((packed)) Rdata_008A684C {
    char field_00[13];
    uint8_t unk_0D[3];
    NfsCodePtr field_10[2];
};
struct __attribute__((packed)) Rdata_008A6930 {
    char field_00[16];
    NfsCodePtr field_10[2];
};
struct __attribute__((packed)) Rdata_008A69AC {
    char field_00[20];
    NfsCodePtr field_14[2];
};
struct __attribute__((packed)) Rdata_008A69C8 {
    char field_00[14];
    uint8_t unk_0E[2];
    NfsCodePtr field_10[2];
};
struct __attribute__((packed)) Rdata_008A6A14 {
    char field_00[16];
    NfsCodePtr field_10[2];
};
struct __attribute__((packed)) Rdata_008A6A2C {
    char field_00[16];
    NfsCodePtr field_10[2];
};
struct __attribute__((packed)) Rdata_008A6A44 {
    char field_00[23];
    uint8_t unk_17[1];
    NfsCodePtr field_18[2];
};
struct __attribute__((packed)) Rdata_008A6A64 {
    char field_00[16];
    NfsCodePtr field_10[2];
};
struct __attribute__((packed)) Rdata_008A6A94 {
    char field_00[15];
    uint8_t unk_0F[1];
    NfsCodePtr field_10[2];
};
struct __attribute__((packed)) Rdata_008A6AAC {
    char field_00[17];
    uint8_t unk_11[3];
    NfsCodePtr field_14[2];
};
struct __attribute__((packed)) Rdata_008A6AC8 {
    char field_00[24];
    NfsCodePtr field_18[2];
};
struct __attribute__((packed)) Rdata_008A6B00 {
    char field_00[15];
    uint8_t unk_0F[1];
    NfsCodePtr field_10[2];
};
struct __attribute__((packed)) Rdata_008A6B24 {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_008A6B38 {
    char field_00[19];
    uint8_t unk_13[1];
    NfsCodePtr field_14[2];
};
struct __attribute__((packed)) Rdata_008A6B98 {
    char field_00[22];
    uint8_t unk_16[2];
    NfsCodePtr field_18[2];
};
struct __attribute__((packed)) Rdata_008A6BB8 {
    char field_00[27];
    uint8_t unk_1B[1];
    NfsCodePtr field_1C[2];
};
struct __attribute__((packed)) Rdata_008A6C4C {
    char field_00[14];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_008A6C5C {
    char field_00[15];
    uint8_t unk_0F[1];
    NfsCodePtr field_10[2];
};
struct __attribute__((packed)) Rdata_008A6C74 {
    char field_00[19];
    uint8_t unk_13[1];
    NfsCodePtr field_14[2];
};
struct __attribute__((packed)) Rdata_008A6C90 {
    char field_00[27];
    uint8_t unk_1B[1];
    NfsCodePtr field_1C[2];
};
struct __attribute__((packed)) Rdata_008A6D0C {
    char field_00[12];
    NfsCodePtr field_0C[2];
};
struct __attribute__((packed)) Rdata_008A6D78 {
    char field_00[15];
    uint8_t unk_0F[1];
    NfsCodePtr field_10[2];
};
struct __attribute__((packed)) Rdata_008A6E64 {
    char field_00[12];
    NfsCodePtr field_0C[2];
};
struct __attribute__((packed)) Rdata_008A6EE8 {
    char field_00[15];
    uint8_t unk_0F[1];
    NfsCodePtr field_10[2];
};
struct __attribute__((packed)) Rdata_008A6F00 {
    char field_00[16];
    NfsCodePtr field_10[2];
};
struct __attribute__((packed)) Rdata_008A6FCC {
    char field_00[14];
    uint8_t unk_0E[2];
    NfsCodePtr field_10[2];
};
struct __attribute__((packed)) Rdata_008A6FE4 {
    char field_00[19];
    uint8_t unk_13[1];
    NfsCodePtr field_14[2];
};
struct __attribute__((packed)) Rdata_008A70B4 {
    char field_00[14];
    uint8_t unk_0E[2];
    NfsCodePtr field_10[2];
};
struct __attribute__((packed)) Rdata_008A71D4 {
    char field_00[13];
    uint8_t unk_0D[3];
    NfsCodePtr field_10[2];
};
struct __attribute__((packed)) Rdata_008A7270 {
    char field_00[13];
    uint8_t unk_0D[3];
    NfsCodePtr field_10[2];
};
struct __attribute__((packed)) Rdata_008A729C {
    char field_00[16];
    NfsCodePtr field_10[2];
};
struct __attribute__((packed)) Rdata_008A72B4 {
    char field_00[17];
    uint8_t unk_11[3];
    NfsCodePtr field_14[2];
};
struct __attribute__((packed)) Rdata_008A7334 {
    char field_00[24];
    NfsCodePtr field_18[2];
};
struct __attribute__((packed)) Rdata_008A7354 {
    char field_00[16];
    NfsCodePtr field_10[2];
};
struct __attribute__((packed)) Rdata_008A73A8 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_008A73D0 {
    char field_00[15];
    uint8_t unk_0F[1];
    NfsCodePtr field_10[2];
};
struct __attribute__((packed)) Rdata_008A7418 {
    char field_00[21];
    uint8_t unk_15[3];
    NfsCodePtr field_18[2];
};
struct __attribute__((packed)) Rdata_008A7438 {
    char field_00[19];
    uint8_t unk_13[1];
    NfsCodePtr field_14[2];
};
struct __attribute__((packed)) Rdata_008A7454 {
    char field_00[25];
    uint8_t unk_19[3];
    NfsCodePtr field_1C[2];
};
struct __attribute__((packed)) Rdata_008A74E8 {
    char field_00[16];
    NfsCodePtr field_10[2];
};
struct __attribute__((packed)) Rdata_008A7534 {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_008A763C {
    char field_00[16];
    NfsCodePtr field_10[2];
};
struct __attribute__((packed)) Rdata_008A7690 {
    char field_00[18];
    uint8_t unk_12[2];
    NfsCodePtr field_14[2];
};
struct __attribute__((packed)) Rdata_008A76AC {
    char field_00[13];
    uint8_t unk_0D[3];
    NfsCodePtr field_10[2];
};
struct __attribute__((packed)) Rdata_008A7720 {
    char field_00[13];
    uint8_t unk_0D[3];
    NfsCodePtr field_10[2];
};
struct __attribute__((packed)) Rdata_008A7770 {
    char field_00[19];
    uint8_t field_13;
};
struct __attribute__((packed)) Rdata_008A7784 {
    char field_00[9];
    uint8_t unk_09[2];
    uint8_t field_0B;
};
using Rdata_008A77B0 = char[8];
using Rdata_008A77B8 = char[24];
struct __attribute__((packed)) Rdata_008A77D0 {
    char field_00[23];
    uint8_t field_17;
};
struct __attribute__((packed)) Rdata_008A77E8 {
    char field_00[14];
    uint8_t unk_0E[1];
    uint8_t field_0F;
};
struct __attribute__((packed)) Rdata_008A7820 {
    char field_00[22];
    uint8_t unk_16[1];
    uint8_t field_17;
};
struct __attribute__((packed)) Rdata_008A7874 {
    char field_00[15];
    uint8_t field_0F;
};
using Rdata_008A7898 = char[20];
struct __attribute__((packed)) Rdata_008A78CC {
    char field_00[5];
    uint8_t unk_05[3];
};
using Rdata_008A78D4 = char[20];
struct __attribute__((packed)) Rdata_008A78F8 {
    char field_00[13];
    uint8_t unk_0D[3];
};
using Rdata_008A7908 = char[16];
struct __attribute__((packed)) Rdata_008A7938 {
    char field_00[10];
    uint8_t unk_0A[1];
    uint8_t field_0B;
};
struct __attribute__((packed)) Rdata_008A7974 {
    char field_00[14];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_008A79F4 {
    char field_00[39];
    uint8_t unk_27[1];
};
using Rdata_008A7A1C = NfsCodePtr[10];
using Rdata_008A7E78 = char[8];
struct __attribute__((packed)) Rdata_008A9418 {
    char field_00[9];
    uint8_t unk_09[3];
};
using Rdata_008A9424 = char[16];
struct __attribute__((packed)) Rdata_008A9434 {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_008A9444 {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_008A9458 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_008A9468 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Group_008D99FC {
    int32_t destroy1_to_state;
    NfsCodePtr destroy1_action;
    uint32_t destroy1_magic;
    uint32_t destroy1_states;
    const void* destroy1_map;
    uint32_t destroy1_try_count;
    const void* destroy1_try_map;
    uint32_t destroy1_ip_count;
    const void* destroy1_ip_map;
    int32_t visit2a_state0;
    NfsCodePtr visit2a_action0;
    int32_t visit2a_state1;
    NfsCodePtr visit2a_action1;
    uint32_t visit2a_magic;
    uint32_t visit2a_states;
    const void* visit2a_map;
    uint32_t visit2a_try_count;
    const void* visit2a_try_map;
    uint32_t visit2a_ip_count;
    const void* visit2a_ip_map;
};
static_assert(sizeof(Group_008D99FC) == 0x50);
struct __attribute__((packed)) Group_008D9C20 {
    uint8_t retired_subrelease_00621BF0[36];
    uint8_t retired_subrelease_00621C70[36];
    int32_t construct1_to_state;
    NfsCodePtr construct1_action;
    uint32_t construct1_magic;
    uint32_t construct1_states;
    const void* construct1_map;
    uint32_t construct1_try_count;
    const void* construct1_try_map;
    uint32_t construct1_ip_count;
    const void* construct1_ip_map;
    int32_t construct2_to_state;
    NfsCodePtr construct2_action;
    uint32_t construct2_magic;
    uint32_t construct2_states;
    const void* construct2_map;
    uint32_t construct2_try_count;
    const void* construct2_try_map;
    uint32_t construct2_ip_count;
    const void* construct2_ip_map;
    uint8_t removed_90[0x24];
    uint8_t retired_subrelease_00621F20[36];
    uint8_t removed_d8[0x24];
    int32_t visit4_state0;
    NfsCodePtr visit4_action0;
    int32_t visit4_state1;
    NfsCodePtr visit4_action1;
    int32_t visit4_state2;
    NfsCodePtr visit4_action2;
    int32_t visit4_state3;
    NfsCodePtr visit4_action3;
    uint32_t visit4_magic;
    uint32_t visit4_states;
    const void* visit4_map;
    uint32_t visit4_try_count;
    const void* visit4_try_map;
    uint32_t visit4_ip_count;
    const void* visit4_ip_map;
    uint8_t retired_subrelease_00622250[36];
    uint8_t retired_subrelease_00622410[36];
    uint8_t removed_180[0x48];
    uint8_t retired_subrelease_00622960[36];
    uint8_t removed_1ec[0x24];
    uint8_t retired_subrelease_00622E60[36];
    int32_t destroy2_to_state;
    NfsCodePtr destroy2_action;
    uint32_t destroy2_magic;
    uint32_t destroy2_states;
    const void* destroy2_map;
    uint32_t destroy2_try_count;
    const void* destroy2_try_map;
    uint32_t destroy2_ip_count;
    const void* destroy2_ip_map;
    uint8_t removed_258[0x24];
    int32_t visit2b_state0;
    NfsCodePtr visit2b_action0;
    int32_t visit2b_state1;
    NfsCodePtr visit2b_action1;
    uint32_t visit2b_magic;
    uint32_t visit2b_states;
    const void* visit2b_map;
    uint32_t visit2b_try_count;
    const void* visit2b_try_map;
    uint32_t visit2b_ip_count;
    const void* visit2b_ip_map;
    uint8_t removed_2a8[0x24];
    uint8_t retired_subrelease_00623380[36];
    uint8_t removed_2f0[0x90];
    uint8_t retired_subrelease_006238B0[36];
    uint8_t removed_3a4[0x24];
    uint8_t retired_subrelease_00623A40[36];
    uint8_t retired_subrelease_00623B40[36];
    uint8_t retired_subrelease_00623CC0[36];
    uint8_t retired_subrelease_00623D40[36];
    int32_t visit5_state0;
    NfsCodePtr visit5_action0;
    int32_t visit5_state1;
    NfsCodePtr visit5_action1;
    int32_t visit5_state2;
    NfsCodePtr visit5_action2;
    int32_t visit5_state3;
    NfsCodePtr visit5_action3;
    int32_t visit5_state4;
    NfsCodePtr visit5_action4;
    uint32_t visit5_magic;
    uint32_t visit5_states;
    const void* visit5_map;
    uint32_t visit5_try_count;
    const void* visit5_try_map;
    uint32_t visit5_ip_count;
    const void* visit5_ip_map;
};
static_assert(offsetof(Group_008D9C20, retired_subrelease_00623D40) == 0x434);
static_assert(offsetof(Group_008D9C20, retired_subrelease_00623CC0) == 0x410);
static_assert(offsetof(Group_008D9C20, retired_subrelease_00623B40) == 0x3ec);
static_assert(offsetof(Group_008D9C20, retired_subrelease_00623A40) == 0x3c8);
static_assert(offsetof(Group_008D9C20, retired_subrelease_006238B0) == 0x380);
static_assert(offsetof(Group_008D9C20, retired_subrelease_00623380) == 0x2cc);
static_assert(offsetof(Group_008D9C20, retired_subrelease_00622E60) == 0x210);
static_assert(offsetof(Group_008D9C20, retired_subrelease_00622960) == 0x1c8);
static_assert(offsetof(Group_008D9C20, retired_subrelease_00622410) == 0x15c);
static_assert(offsetof(Group_008D9C20, retired_subrelease_00622250) == 0x138);
static_assert(offsetof(Group_008D9C20, retired_subrelease_00621F20) == 0xb4);
static_assert(offsetof(Group_008D9C20, retired_subrelease_00621C70) == 0x24);
static_assert(offsetof(Group_008D9C20, retired_subrelease_00621BF0) == 0x0);
static_assert(offsetof(Group_008D99FC, destroy1_to_state) == 0x0);
static_assert(offsetof(Group_008D99FC, destroy1_magic) == 0x8);
static_assert(offsetof(Group_008D99FC, destroy1_map) == 0x10);
static_assert(offsetof(Group_008D9C20, destroy2_to_state) == 0x234);
static_assert(offsetof(Group_008D9C20, destroy2_magic) == 0x23c);
static_assert(offsetof(Group_008D9C20, destroy2_map) == 0x244);
static_assert(offsetof(Group_008D9C20, construct1_magic) == 0x50);
static_assert(offsetof(Group_008D9C20, construct2_magic) == 0x74);
static_assert(sizeof(Group_008D9C20) == 0x49c);
static_assert(offsetof(Group_008D99FC, visit2a_magic) == 0x34);
static_assert(offsetof(Group_008D9C20, visit2b_magic) == 0x28c);
static_assert(offsetof(Group_008D9C20, visit4_magic) == 0x11c);
static_assert(offsetof(Group_008D9C20, visit5_magic) == 0x480);
struct __attribute__((packed)) Group_008DA170 {
    uint8_t removed_00[12];  // с 0x008DA170: снято 252 байт (removed.txt)
};
extern NFS_COPY_READONLY Rdata_00890BE0 rdata_00890BE0 __asm__("rdata_00890BE0");
extern NFS_COPY_READONLY Rdata_00890C24 rdata_00890C24 __asm__("rdata_00890C24");
extern NFS_COPY_READONLY Rdata_00890C30 rdata_00890C30 __asm__("rdata_00890C30");
extern NFS_COPY_READONLY Rdata_00890C48 rdata_00890C48 __asm__("rdata_00890C48");
extern NFS_COPY_READONLY Rdata_00890C58 rdata_00890C58 __asm__("rdata_00890C58");
extern NFS_COPY_READONLY Rdata_00890C6C rdata_00890C6C __asm__("rdata_00890C6C");
extern NFS_COPY_READONLY Rdata_00890C80 rdata_00890C80 __asm__("rdata_00890C80");
extern NFS_COPY_READONLY Rdata_00890C90 rdata_00890C90 __asm__("rdata_00890C90");
extern NFS_COPY_READONLY Rdata_00890C9C rdata_00890C9C __asm__("rdata_00890C9C");
extern NFS_COPY_READONLY Rdata_00890CB0 rdata_00890CB0 __asm__("rdata_00890CB0");
extern NFS_COPY_READONLY Rdata_00890CC0 rdata_00890CC0 __asm__("rdata_00890CC0");
extern NFS_COPY_READONLY Rdata_00890D98 rdata_00890D98 __asm__("rdata_00890D98");
extern NFS_COPY_READONLY Rdata_00890E0C rdata_00890E0C __asm__("rdata_00890E0C");
extern NFS_COPY_READONLY Rdata_00891228 rdata_00891228 __asm__("rdata_00891228");
extern NFS_COPY_READONLY Rdata_00892EA0 rdata_00892EA0 __asm__("rdata_00892EA0");
extern NFS_COPY_READONLY Rdata_00892EB8 rdata_00892EB8 __asm__("rdata_00892EB8");
extern NFS_COPY_READONLY Rdata_00892ECC rdata_00892ECC __asm__("rdata_00892ECC");
extern NFS_COPY_READONLY Rdata_00892ED8 rdata_00892ED8 __asm__("rdata_00892ED8");
extern NFS_COPY_READONLY Rdata_00892EE8 rdata_00892EE8 __asm__("rdata_00892EE8");
extern NFS_COPY_READONLY Rdata_00894AF8 rdata_00894AF8 __asm__("rdata_00894AF8");
extern NFS_COPY_READONLY Rdata_00894B0C rdata_00894B0C __asm__("rdata_00894B0C");
extern NFS_COPY_READONLY Rdata_00894B2C rdata_00894B2C __asm__("rdata_00894B2C");
extern NFS_COPY_READONLY Rdata_00895FFC rdata_00895FFC __asm__("rdata_00895FFC");
extern NFS_COPY_READONLY Rdata_00896008 rdata_00896008 __asm__("rdata_00896008");
extern NFS_COPY_READONLY Rdata_00896018 rdata_00896018 __asm__("rdata_00896018");
extern NFS_COPY_READONLY Rdata_00896024 rdata_00896024 __asm__("rdata_00896024");
extern NFS_COPY_READONLY Rdata_00896030 rdata_00896030 __asm__("rdata_00896030");
extern NFS_COPY_READONLY Rdata_00896814 rdata_00896814 __asm__("rdata_00896814");
extern NFS_COPY_READONLY Rdata_00896BC4 rdata_00896BC4 __asm__("rdata_00896BC4");
extern NFS_COPY_READONLY Rdata_00896BDC rdata_00896BDC __asm__("rdata_00896BDC");
extern NFS_COPY_READONLY Rdata_00896DA8 rdata_00896DA8 __asm__("rdata_00896DA8");
extern NFS_COPY_READONLY Rdata_008983D4 rdata_008983D4 __asm__("rdata_008983D4");
extern NFS_COPY_READONLY Rdata_0089B110 rdata_0089B110 __asm__("rdata_0089B110");
extern NFS_COPY_READONLY Rdata_0089B174 rdata_0089B174 __asm__("rdata_0089B174");
extern NFS_COPY_READONLY Rdata_008A0664 rdata_008A0664 __asm__("rdata_008A0664");
extern NFS_COPY_READONLY Rdata_008A0688 rdata_008A0688 __asm__("rdata_008A0688");
extern NFS_COPY_READONLY Rdata_008A06A0 rdata_008A06A0 __asm__("rdata_008A06A0");
extern NFS_COPY_READONLY Rdata_008A06BC rdata_008A06BC __asm__("rdata_008A06BC");
extern NFS_COPY_READONLY Rdata_008A34C0 rdata_008A34C0 __asm__("rdata_008A34C0");
extern NFS_COPY_READONLY Rdata_008A381C rdata_008A381C __asm__("rdata_008A381C");
extern NFS_COPY_READONLY Rdata_008A3844 rdata_008A3844 __asm__("rdata_008A3844");
extern NFS_COPY_READONLY Rdata_008A3854 rdata_008A3854 __asm__("rdata_008A3854");
extern NFS_COPY_READONLY Rdata_008A3864 rdata_008A3864 __asm__("rdata_008A3864");
extern NFS_COPY_READONLY Rdata_008A3880 rdata_008A3880 __asm__("rdata_008A3880");
extern NFS_COPY_READONLY Rdata_008A388C rdata_008A388C __asm__("rdata_008A388C");
extern NFS_COPY_READONLY Rdata_008A3898 rdata_008A3898 __asm__("rdata_008A3898");
extern NFS_COPY_READONLY Rdata_008A38A8 rdata_008A38A8 __asm__("rdata_008A38A8");
extern NFS_COPY_READONLY Rdata_008A38C0 rdata_008A38C0 __asm__("rdata_008A38C0");
extern NFS_COPY_READONLY Rdata_008A38D8 rdata_008A38D8 __asm__("rdata_008A38D8");
extern NFS_COPY_READONLY Rdata_008A393C rdata_008A393C __asm__("rdata_008A393C");
extern NFS_COPY_READONLY Rdata_008A3958 rdata_008A3958 __asm__("rdata_008A3958");
extern NFS_COPY_READONLY Rdata_008A396C rdata_008A396C __asm__("rdata_008A396C");
extern NFS_COPY_READONLY Rdata_008A3990 rdata_008A3990 __asm__("rdata_008A3990");
extern NFS_COPY_READONLY Rdata_008A3D30 rdata_008A3D30 __asm__("rdata_008A3D30");
extern NFS_COPY_READONLY Rdata_008A3D40 rdata_008A3D40 __asm__("rdata_008A3D40");
extern NFS_COPY_READONLY Rdata_008A3D54 rdata_008A3D54 __asm__("rdata_008A3D54");
extern NFS_COPY_READONLY Rdata_008A3D6C rdata_008A3D6C __asm__("rdata_008A3D6C");
extern NFS_COPY_READONLY Rdata_008A3D80 rdata_008A3D80 __asm__("rdata_008A3D80");
extern NFS_COPY_READONLY Rdata_008A3D98 rdata_008A3D98 __asm__("rdata_008A3D98");
extern NFS_COPY_READONLY Rdata_008A569C rdata_008A569C __asm__("rdata_008A569C");
extern NFS_COPY_READONLY Rdata_008A56B2 rdata_008A56B2 __asm__("rdata_008A56B2");
extern NFS_COPY_READONLY Rdata_008A5AA8 rdata_008A5AA8 __asm__("rdata_008A5AA8");
extern NFS_COPY_READONLY Rdata_008A5AB8 rdata_008A5AB8 __asm__("rdata_008A5AB8");
extern NFS_COPY_READONLY Rdata_008A5ACC rdata_008A5ACC __asm__("rdata_008A5ACC");
extern NFS_COPY_READONLY Rdata_008A5ADC rdata_008A5ADC __asm__("rdata_008A5ADC");
extern NFS_COPY_READONLY Rdata_008A5AF4 rdata_008A5AF4 __asm__("rdata_008A5AF4");
extern NFS_COPY_READONLY Rdata_008A5B10 rdata_008A5B10 __asm__("rdata_008A5B10");
extern NFS_COPY_READONLY Rdata_008A5B2C rdata_008A5B2C __asm__("rdata_008A5B2C");
extern NFS_COPY_READONLY Rdata_008A5B44 rdata_008A5B44 __asm__("rdata_008A5B44");
extern NFS_COPY_READONLY Rdata_008A5B5C rdata_008A5B5C __asm__("rdata_008A5B5C");
extern NFS_COPY_READONLY Rdata_008A5B74 rdata_008A5B74 __asm__("rdata_008A5B74");
extern NFS_COPY_READONLY Rdata_008A5B8C rdata_008A5B8C __asm__("rdata_008A5B8C");
extern NFS_COPY_READONLY Rdata_008A5BA4 rdata_008A5BA4 __asm__("rdata_008A5BA4");
extern NFS_COPY_READONLY Rdata_008A5BBC rdata_008A5BBC __asm__("rdata_008A5BBC");
extern NFS_COPY_READONLY Rdata_008A5BD4 rdata_008A5BD4 __asm__("rdata_008A5BD4");
extern NFS_COPY_READONLY Rdata_008A5BEC rdata_008A5BEC __asm__("rdata_008A5BEC");
extern NFS_COPY_READONLY Rdata_008A5C04 rdata_008A5C04 __asm__("rdata_008A5C04");
extern NFS_COPY_READONLY Rdata_008A5C1C rdata_008A5C1C __asm__("rdata_008A5C1C");
extern NFS_COPY_READONLY Rdata_008A5C34 rdata_008A5C34 __asm__("rdata_008A5C34");
extern NFS_COPY_READONLY Rdata_008A5C4C rdata_008A5C4C __asm__("rdata_008A5C4C");
extern NFS_COPY_READONLY Rdata_008A5C68 rdata_008A5C68 __asm__("rdata_008A5C68");
extern NFS_COPY_READONLY Rdata_008A5C84 rdata_008A5C84 __asm__("rdata_008A5C84");
extern NFS_COPY_READONLY Rdata_008A5CA0 rdata_008A5CA0 __asm__("rdata_008A5CA0");
extern NFS_COPY_READONLY Rdata_008A5CBC rdata_008A5CBC __asm__("rdata_008A5CBC");
extern NFS_COPY_READONLY Rdata_008A5CD4 rdata_008A5CD4 __asm__("rdata_008A5CD4");
extern NFS_COPY_READONLY Rdata_008A5CE8 rdata_008A5CE8 __asm__("rdata_008A5CE8");
extern NFS_COPY_READONLY Rdata_008A5D00 rdata_008A5D00 __asm__("rdata_008A5D00");
extern NFS_COPY_READONLY Rdata_008A5D14 rdata_008A5D14 __asm__("rdata_008A5D14");
extern NFS_COPY_READONLY Rdata_008A5D2C rdata_008A5D2C __asm__("rdata_008A5D2C");
extern NFS_COPY_READONLY Rdata_008A5D44 rdata_008A5D44 __asm__("rdata_008A5D44");
extern NFS_COPY_READONLY Rdata_008A5D58 rdata_008A5D58 __asm__("rdata_008A5D58");
extern NFS_COPY_READONLY Rdata_008A5D6C rdata_008A5D6C __asm__("rdata_008A5D6C");
extern NFS_COPY_READONLY Rdata_008A5D84 rdata_008A5D84 __asm__("rdata_008A5D84");
extern NFS_COPY_READONLY Rdata_008A5D9C rdata_008A5D9C __asm__("rdata_008A5D9C");
extern NFS_COPY_READONLY Rdata_008A5DB4 rdata_008A5DB4 __asm__("rdata_008A5DB4");
extern NFS_COPY_READONLY Rdata_008A5DCC rdata_008A5DCC __asm__("rdata_008A5DCC");
extern NFS_COPY_READONLY Rdata_008A5DE0 rdata_008A5DE0 __asm__("rdata_008A5DE0");
extern NFS_COPY_READONLY Rdata_008A5DF4 rdata_008A5DF4 __asm__("rdata_008A5DF4");
extern NFS_COPY_READONLY Rdata_008A5E04 rdata_008A5E04 __asm__("rdata_008A5E04");
extern NFS_COPY_READONLY Rdata_008A5E18 rdata_008A5E18 __asm__("rdata_008A5E18");
extern NFS_COPY_READONLY Rdata_008A5E2C rdata_008A5E2C __asm__("rdata_008A5E2C");
extern NFS_COPY_READONLY Rdata_008A5E3C rdata_008A5E3C __asm__("rdata_008A5E3C");
extern NFS_COPY_READONLY Rdata_008A5E4C rdata_008A5E4C __asm__("rdata_008A5E4C");
extern NFS_COPY_READONLY Rdata_008A5E5C rdata_008A5E5C __asm__("rdata_008A5E5C");
extern NFS_COPY_READONLY Rdata_008A5E70 rdata_008A5E70 __asm__("rdata_008A5E70");
extern NFS_COPY_READONLY Rdata_008A5E8C rdata_008A5E8C __asm__("rdata_008A5E8C");
extern NFS_COPY_READONLY Rdata_008A5EA4 rdata_008A5EA4 __asm__("rdata_008A5EA4");
extern NFS_COPY_READONLY Rdata_008A5EB4 rdata_008A5EB4 __asm__("rdata_008A5EB4");
extern NFS_COPY_READONLY Rdata_008A5EC4 rdata_008A5EC4 __asm__("rdata_008A5EC4");
extern NFS_COPY_READONLY Rdata_008A5ED4 rdata_008A5ED4 __asm__("rdata_008A5ED4");
extern NFS_COPY_READONLY Rdata_008A5EE4 rdata_008A5EE4 __asm__("rdata_008A5EE4");
extern NFS_COPY_READONLY Rdata_008A5EF4 rdata_008A5EF4 __asm__("rdata_008A5EF4");
extern NFS_COPY_READONLY Rdata_008A5F04 rdata_008A5F04 __asm__("rdata_008A5F04");
extern NFS_COPY_READONLY Rdata_008A5F1C rdata_008A5F1C __asm__("rdata_008A5F1C");
extern NFS_COPY_READONLY Rdata_008A5F30 rdata_008A5F30 __asm__("rdata_008A5F30");
extern NFS_COPY_READONLY Rdata_008A5F40 rdata_008A5F40 __asm__("rdata_008A5F40");
extern NFS_COPY_READONLY Rdata_008A5F50 rdata_008A5F50 __asm__("rdata_008A5F50");
extern NFS_COPY_READONLY Rdata_008A5F68 rdata_008A5F68 __asm__("rdata_008A5F68");
extern NFS_COPY_READONLY Rdata_008A5F7C rdata_008A5F7C __asm__("rdata_008A5F7C");
extern NFS_COPY_READONLY Rdata_008A5F9C rdata_008A5F9C __asm__("rdata_008A5F9C");
extern NFS_COPY_READONLY Rdata_008A5FB8 rdata_008A5FB8 __asm__("rdata_008A5FB8");
extern NFS_COPY_READONLY Rdata_008A5FD4 rdata_008A5FD4 __asm__("rdata_008A5FD4");
extern NFS_COPY_READONLY Rdata_008A5FEC rdata_008A5FEC __asm__("rdata_008A5FEC");
extern NFS_COPY_READONLY Rdata_008A6000 rdata_008A6000 __asm__("rdata_008A6000");
extern NFS_COPY_READONLY Rdata_008A601C rdata_008A601C __asm__("rdata_008A601C");
extern NFS_COPY_READONLY Rdata_008A6034 rdata_008A6034 __asm__("rdata_008A6034");
extern NFS_COPY_READONLY Rdata_008A6048 rdata_008A6048 __asm__("rdata_008A6048");
extern NFS_COPY_READONLY Rdata_008A6060 rdata_008A6060 __asm__("rdata_008A6060");
extern NFS_COPY_READONLY Rdata_008A6074 rdata_008A6074 __asm__("rdata_008A6074");
extern NFS_COPY_READONLY Rdata_008A6090 rdata_008A6090 __asm__("rdata_008A6090");
extern NFS_COPY_READONLY Rdata_008A60A8 rdata_008A60A8 __asm__("rdata_008A60A8");
extern NFS_COPY_READONLY Rdata_008A60C0 rdata_008A60C0 __asm__("rdata_008A60C0");
extern NFS_COPY_READONLY Rdata_008A60D8 rdata_008A60D8 __asm__("rdata_008A60D8");
extern NFS_COPY_READONLY Rdata_008A60F0 rdata_008A60F0 __asm__("rdata_008A60F0");
extern NFS_COPY_READONLY Rdata_008A6108 rdata_008A6108 __asm__("rdata_008A6108");
extern NFS_COPY_READONLY Rdata_008A6120 rdata_008A6120 __asm__("rdata_008A6120");
extern NFS_COPY_READONLY Rdata_008A6134 rdata_008A6134 __asm__("rdata_008A6134");
extern NFS_COPY_READONLY Rdata_008A614C rdata_008A614C __asm__("rdata_008A614C");
extern NFS_COPY_READONLY Rdata_008A6168 rdata_008A6168 __asm__("rdata_008A6168");
extern NFS_COPY_READONLY Rdata_008A6184 rdata_008A6184 __asm__("rdata_008A6184");
extern NFS_COPY_READONLY Rdata_008A619C rdata_008A619C __asm__("rdata_008A619C");
extern NFS_COPY_READONLY Rdata_008A61B4 rdata_008A61B4 __asm__("rdata_008A61B4");
extern NFS_COPY_READONLY Rdata_008A61D0 rdata_008A61D0 __asm__("rdata_008A61D0");
extern NFS_COPY_READONLY Rdata_008A61E8 rdata_008A61E8 __asm__("rdata_008A61E8");
extern NFS_COPY_READONLY Rdata_008A6200 rdata_008A6200 __asm__("rdata_008A6200");
extern NFS_COPY_READONLY Rdata_008A6218 rdata_008A6218 __asm__("rdata_008A6218");
extern NFS_COPY_READONLY Rdata_008A622C rdata_008A622C __asm__("rdata_008A622C");
extern NFS_COPY_READONLY Rdata_008A62D8 rdata_008A62D8 __asm__("rdata_008A62D8");
extern NFS_COPY_READONLY Rdata_008A62F0 rdata_008A62F0 __asm__("rdata_008A62F0");
extern NFS_COPY_READONLY Rdata_008A6308 rdata_008A6308 __asm__("rdata_008A6308");
extern NFS_COPY_READONLY Rdata_008A6320 rdata_008A6320 __asm__("rdata_008A6320");
extern NFS_COPY_READONLY Rdata_008A6338 rdata_008A6338 __asm__("rdata_008A6338");
extern NFS_COPY_READONLY Rdata_008A6350 rdata_008A6350 __asm__("rdata_008A6350");
extern NFS_COPY_READONLY Rdata_008A6368 rdata_008A6368 __asm__("rdata_008A6368");
extern NFS_COPY_READONLY Rdata_008A6380 rdata_008A6380 __asm__("rdata_008A6380");
extern NFS_COPY_READONLY Rdata_008A6398 rdata_008A6398 __asm__("rdata_008A6398");
extern NFS_COPY_READONLY Rdata_008A63B0 rdata_008A63B0 __asm__("rdata_008A63B0");
extern NFS_COPY_READONLY Rdata_008A63CC rdata_008A63CC __asm__("rdata_008A63CC");
extern NFS_COPY_READONLY Rdata_008A63E4 rdata_008A63E4 __asm__("rdata_008A63E4");
extern NFS_COPY_READONLY Rdata_008A63FC rdata_008A63FC __asm__("rdata_008A63FC");
extern NFS_COPY_READONLY Rdata_008A6414 rdata_008A6414 __asm__("rdata_008A6414");
extern NFS_COPY_READONLY Rdata_008A642C rdata_008A642C __asm__("rdata_008A642C");
extern NFS_COPY_READONLY Rdata_008A6444 rdata_008A6444 __asm__("rdata_008A6444");
extern NFS_COPY_READONLY Rdata_008A6458 rdata_008A6458 __asm__("rdata_008A6458");
extern NFS_COPY_READONLY Rdata_008A6470 rdata_008A6470 __asm__("rdata_008A6470");
extern NFS_COPY_READONLY Rdata_008A6484 rdata_008A6484 __asm__("rdata_008A6484");
extern NFS_COPY_READONLY Rdata_008A6498 rdata_008A6498 __asm__("rdata_008A6498");
extern NFS_COPY_READONLY Rdata_008A64AC rdata_008A64AC __asm__("rdata_008A64AC");
extern NFS_COPY_READONLY Rdata_008A64C4 rdata_008A64C4 __asm__("rdata_008A64C4");
extern NFS_COPY_READONLY Rdata_008A64DC rdata_008A64DC __asm__("rdata_008A64DC");
extern NFS_COPY_READONLY Rdata_008A64F4 rdata_008A64F4 __asm__("rdata_008A64F4");
extern NFS_COPY_READONLY Rdata_008A6508 rdata_008A6508 __asm__("rdata_008A6508");
extern NFS_COPY_READONLY Rdata_008A651C rdata_008A651C __asm__("rdata_008A651C");
extern NFS_COPY_READONLY Rdata_008A6534 rdata_008A6534 __asm__("rdata_008A6534");
extern NFS_COPY_READONLY Rdata_008A654C rdata_008A654C __asm__("rdata_008A654C");
extern NFS_COPY_READONLY Rdata_008A6564 rdata_008A6564 __asm__("rdata_008A6564");
extern NFS_COPY_READONLY Rdata_008A657C rdata_008A657C __asm__("rdata_008A657C");
extern NFS_COPY_READONLY Rdata_008A658C rdata_008A658C __asm__("rdata_008A658C");
extern NFS_COPY_READONLY Rdata_008A659C rdata_008A659C __asm__("rdata_008A659C");
extern NFS_COPY_READONLY Rdata_008A65B0 rdata_008A65B0 __asm__("rdata_008A65B0");
extern NFS_COPY_READONLY Rdata_008A65C4 rdata_008A65C4 __asm__("rdata_008A65C4");
extern NFS_COPY_READONLY Rdata_008A65D4 rdata_008A65D4 __asm__("rdata_008A65D4");
extern NFS_COPY_READONLY Rdata_008A65EC rdata_008A65EC __asm__("rdata_008A65EC");
extern NFS_COPY_READONLY Rdata_008A6600 rdata_008A6600 __asm__("rdata_008A6600");
extern NFS_COPY_READONLY Rdata_008A6618 rdata_008A6618 __asm__("rdata_008A6618");
extern NFS_COPY_READONLY Rdata_008A6630 rdata_008A6630 __asm__("rdata_008A6630");
extern NFS_COPY_READONLY Rdata_008A6644 rdata_008A6644 __asm__("rdata_008A6644");
extern NFS_COPY_READONLY Rdata_008A6654 rdata_008A6654 __asm__("rdata_008A6654");
extern NFS_COPY_READONLY Rdata_008A666C rdata_008A666C __asm__("rdata_008A666C");
extern NFS_COPY_READONLY Rdata_008A6680 rdata_008A6680 __asm__("rdata_008A6680");
extern NFS_COPY_READONLY Rdata_008A6698 rdata_008A6698 __asm__("rdata_008A6698");
extern NFS_COPY_READONLY Rdata_008A66B0 rdata_008A66B0 __asm__("rdata_008A66B0");
extern NFS_COPY_READONLY Rdata_008A6708 rdata_008A6708 __asm__("rdata_008A6708");
extern NFS_COPY_READONLY Rdata_008A684C rdata_008A684C __asm__("rdata_008A684C");
extern NFS_COPY_READONLY Rdata_008A6930 rdata_008A6930 __asm__("rdata_008A6930");
extern NFS_COPY_READONLY Rdata_008A69AC rdata_008A69AC __asm__("rdata_008A69AC");
extern NFS_COPY_READONLY Rdata_008A69C8 rdata_008A69C8 __asm__("rdata_008A69C8");
extern NFS_COPY_READONLY Rdata_008A6A14 rdata_008A6A14 __asm__("rdata_008A6A14");
extern NFS_COPY_READONLY Rdata_008A6A2C rdata_008A6A2C __asm__("rdata_008A6A2C");
extern NFS_COPY_READONLY Rdata_008A6A44 rdata_008A6A44 __asm__("rdata_008A6A44");
extern NFS_COPY_READONLY Rdata_008A6A64 rdata_008A6A64 __asm__("rdata_008A6A64");
extern NFS_COPY_READONLY Rdata_008A6A94 rdata_008A6A94 __asm__("rdata_008A6A94");
extern NFS_COPY_READONLY Rdata_008A6AAC rdata_008A6AAC __asm__("rdata_008A6AAC");
extern NFS_COPY_READONLY Rdata_008A6AC8 rdata_008A6AC8 __asm__("rdata_008A6AC8");
extern NFS_COPY_READONLY Rdata_008A6B00 rdata_008A6B00 __asm__("rdata_008A6B00");
extern NFS_COPY_READONLY Rdata_008A6B24 rdata_008A6B24 __asm__("rdata_008A6B24");
extern NFS_COPY_READONLY Rdata_008A6B38 rdata_008A6B38 __asm__("rdata_008A6B38");
extern NFS_COPY_READONLY Rdata_008A6B98 rdata_008A6B98 __asm__("rdata_008A6B98");
extern NFS_COPY_READONLY Rdata_008A6BB8 rdata_008A6BB8 __asm__("rdata_008A6BB8");
extern NFS_COPY_READONLY Rdata_008A6C4C rdata_008A6C4C __asm__("rdata_008A6C4C");
extern NFS_COPY_READONLY Rdata_008A6C5C rdata_008A6C5C __asm__("rdata_008A6C5C");
extern NFS_COPY_READONLY Rdata_008A6C74 rdata_008A6C74 __asm__("rdata_008A6C74");
extern NFS_COPY_READONLY Rdata_008A6C90 rdata_008A6C90 __asm__("rdata_008A6C90");
extern NFS_COPY_READONLY Rdata_008A6D0C rdata_008A6D0C __asm__("rdata_008A6D0C");
extern NFS_COPY_READONLY Rdata_008A6D78 rdata_008A6D78 __asm__("rdata_008A6D78");
extern NFS_COPY_READONLY Rdata_008A6E64 rdata_008A6E64 __asm__("rdata_008A6E64");
extern NFS_COPY_READONLY Rdata_008A6EE8 rdata_008A6EE8 __asm__("rdata_008A6EE8");
extern NFS_COPY_READONLY Rdata_008A6F00 rdata_008A6F00 __asm__("rdata_008A6F00");
extern NFS_COPY_READONLY Rdata_008A6FCC rdata_008A6FCC __asm__("rdata_008A6FCC");
extern NFS_COPY_READONLY Rdata_008A6FE4 rdata_008A6FE4 __asm__("rdata_008A6FE4");
extern NFS_COPY_READONLY Rdata_008A70B4 rdata_008A70B4 __asm__("rdata_008A70B4");
extern NFS_COPY_READONLY Rdata_008A71D4 rdata_008A71D4 __asm__("rdata_008A71D4");
extern NFS_COPY_READONLY Rdata_008A7270 rdata_008A7270 __asm__("rdata_008A7270");
extern NFS_COPY_READONLY Rdata_008A729C rdata_008A729C __asm__("rdata_008A729C");
extern NFS_COPY_READONLY Rdata_008A72B4 rdata_008A72B4 __asm__("rdata_008A72B4");
extern NFS_COPY_READONLY Rdata_008A7334 rdata_008A7334 __asm__("rdata_008A7334");
extern NFS_COPY_READONLY Rdata_008A7354 rdata_008A7354 __asm__("rdata_008A7354");
extern NFS_COPY_READONLY Rdata_008A73A8 rdata_008A73A8 __asm__("rdata_008A73A8");
extern NFS_COPY_READONLY Rdata_008A73D0 rdata_008A73D0 __asm__("rdata_008A73D0");
extern NFS_COPY_READONLY Rdata_008A7418 rdata_008A7418 __asm__("rdata_008A7418");
extern NFS_COPY_READONLY Rdata_008A7438 rdata_008A7438 __asm__("rdata_008A7438");
extern NFS_COPY_READONLY Rdata_008A7454 rdata_008A7454 __asm__("rdata_008A7454");
extern NFS_COPY_READONLY Rdata_008A74E8 rdata_008A74E8 __asm__("rdata_008A74E8");
extern NFS_COPY_READONLY Rdata_008A7534 rdata_008A7534 __asm__("rdata_008A7534");
extern NFS_COPY_READONLY Rdata_008A763C rdata_008A763C __asm__("rdata_008A763C");
extern NFS_COPY_READONLY Rdata_008A7690 rdata_008A7690 __asm__("rdata_008A7690");
extern NFS_COPY_READONLY Rdata_008A76AC rdata_008A76AC __asm__("rdata_008A76AC");
extern NFS_COPY_READONLY Rdata_008A7720 rdata_008A7720 __asm__("rdata_008A7720");
extern NFS_COPY_READONLY Rdata_008A7770 rdata_008A7770 __asm__("rdata_008A7770");
extern NFS_COPY_READONLY Rdata_008A7784 rdata_008A7784 __asm__("rdata_008A7784");
extern NFS_COPY_READONLY Rdata_008A77B0 rdata_008A77B0 __asm__("rdata_008A77B0");
extern NFS_COPY_READONLY Rdata_008A77B8 rdata_008A77B8 __asm__("rdata_008A77B8");
extern NFS_COPY_READONLY Rdata_008A77D0 rdata_008A77D0 __asm__("rdata_008A77D0");
extern NFS_COPY_READONLY Rdata_008A77E8 rdata_008A77E8 __asm__("rdata_008A77E8");
extern NFS_COPY_READONLY Rdata_008A7820 rdata_008A7820 __asm__("rdata_008A7820");
extern NFS_COPY_READONLY Rdata_008A7874 rdata_008A7874 __asm__("rdata_008A7874");
extern NFS_COPY_READONLY Rdata_008A7898 rdata_008A7898 __asm__("rdata_008A7898");
extern NFS_COPY_READONLY Rdata_008A78CC rdata_008A78CC __asm__("rdata_008A78CC");
extern NFS_COPY_READONLY Rdata_008A78D4 rdata_008A78D4 __asm__("rdata_008A78D4");
extern NFS_COPY_READONLY Rdata_008A78F8 rdata_008A78F8 __asm__("rdata_008A78F8");
extern NFS_COPY_READONLY Rdata_008A7908 rdata_008A7908 __asm__("rdata_008A7908");
extern NFS_COPY_READONLY Rdata_008A7938 rdata_008A7938 __asm__("rdata_008A7938");
extern NFS_COPY_READONLY Rdata_008A7974 rdata_008A7974 __asm__("rdata_008A7974");
extern NFS_COPY_READONLY Rdata_008A79F4 rdata_008A79F4 __asm__("rdata_008A79F4");
extern NFS_COPY_READONLY Rdata_008A7A1C rdata_008A7A1C __asm__("rdata_008A7A1C");
extern NFS_COPY_READONLY Rdata_008A7E78 rdata_008A7E78 __asm__("rdata_008A7E78");
extern NFS_COPY_READONLY Rdata_008A9418 rdata_008A9418 __asm__("rdata_008A9418");
extern NFS_COPY_READONLY Rdata_008A9424 rdata_008A9424 __asm__("rdata_008A9424");
extern NFS_COPY_READONLY Rdata_008A9434 rdata_008A9434 __asm__("rdata_008A9434");
extern NFS_COPY_READONLY Rdata_008A9444 rdata_008A9444 __asm__("rdata_008A9444");
extern NFS_COPY_READONLY Rdata_008A9458 rdata_008A9458 __asm__("rdata_008A9458");
extern NFS_COPY_READONLY Rdata_008A9468 rdata_008A9468 __asm__("rdata_008A9468");
extern Data_008F61C8 data_008F61C8 __asm__("data_008F61C8");
extern Data_008F6450 data_008F6450 __asm__("data_008F6450");
extern Data_008F66D0 data_008F66D0 __asm__("data_008F66D0");
extern Data_008F6728 data_008F6728 __asm__("data_008F6728");
extern NfsPtr data_008F672C __asm__("data_008F672C");
extern Data_008F7DCC data_008F7DCC __asm__("data_008F7DCC");
extern uint32_t data_00901ACC __asm__("data_00901ACC");
extern Data_00901AD0 data_00901AD0 __asm__("data_00901AD0");
extern float data_00901AEC __asm__("data_00901AEC");
extern uint32_t data_0090D8F8 __asm__("data_0090D8F8");
extern uint32_t data_0090D8FC __asm__("data_0090D8FC");
extern uint32_t data_0090D900 __asm__("data_0090D900");
extern uint32_t data_0090D904 __asm__("data_0090D904");
extern uint32_t data_0090D908 __asm__("data_0090D908");
extern uint32_t data_0090D90C __asm__("data_0090D90C");
extern uint32_t data_0090D910 __asm__("data_0090D910");
extern uint32_t data_0090D914 __asm__("data_0090D914");
extern uint32_t data_0090D918 __asm__("data_0090D918");
extern uint32_t data_0090D91C __asm__("data_0090D91C");
extern uint32_t data_0090D920 __asm__("data_0090D920");
extern uint32_t data_0090D924 __asm__("data_0090D924");
extern uint32_t data_0090D928 __asm__("data_0090D928");
extern uint32_t data_0090D92C __asm__("data_0090D92C");
extern uint32_t data_0090D930 __asm__("data_0090D930");
extern uint32_t data_0090D934 __asm__("data_0090D934");
extern uint32_t data_0090D938 __asm__("data_0090D938");
extern uint32_t data_0090D93C __asm__("data_0090D93C");
extern uint32_t data_0090D940 __asm__("data_0090D940");
extern uint32_t data_0090D944 __asm__("data_0090D944");
extern uint32_t data_0090D948 __asm__("data_0090D948");
extern uint32_t data_0090D94C __asm__("data_0090D94C");
extern uint32_t data_0090D950 __asm__("data_0090D950");
extern uint32_t data_0090D954 __asm__("data_0090D954");
extern uint32_t data_0090D958 __asm__("data_0090D958");
extern uint32_t data_0090D95C __asm__("data_0090D95C");
extern uint32_t data_0090D960 __asm__("data_0090D960");
extern uint32_t data_0090D964 __asm__("data_0090D964");
extern uint32_t data_0090D968 __asm__("data_0090D968");
extern uint32_t data_0090D96C __asm__("data_0090D96C");
extern uint32_t bss_00911214 __asm__("bss_00911214");
extern uint32_t bss_00911218 __asm__("bss_00911218");
extern uint32_t bss_0091121C __asm__("bss_0091121C");
extern uint32_t bss_00911220 __asm__("bss_00911220");
extern uint32_t bss_00911224 __asm__("bss_00911224");
extern uint32_t bss_00911228 __asm__("bss_00911228");
extern uint32_t bss_0091122C __asm__("bss_0091122C");
extern uint32_t bss_00911230 __asm__("bss_00911230");
extern uint32_t bss_00913BEC __asm__("bss_00913BEC");
extern Bss_00913BF0 bss_00913BF0 __asm__("bss_00913BF0");
extern uint32_t bss_00913C1C __asm__("bss_00913C1C");
extern uint32_t bss_00913C20 __asm__("bss_00913C20");
extern uint32_t bss_00913C24 __asm__("bss_00913C24");
extern uint32_t bss_00913C28 __asm__("bss_00913C28");
extern uint32_t bss_00913C2C __asm__("bss_00913C2C");
extern uint32_t bss_00913C30 __asm__("bss_00913C30");
extern uint32_t bss_00913C34 __asm__("bss_00913C34");
extern uint32_t bss_00913C38 __asm__("bss_00913C38");
extern uint32_t bss_00914AA0 __asm__("bss_00914AA0");
extern Bss_00914AA4 bss_00914AA4 __asm__("bss_00914AA4");
extern Bss_00915FF8 bss_00915FF8 __asm__("bss_00915FF8");
extern uint32_t bss_0091CC4C __asm__("bss_0091CC4C");
extern uint32_t bss_0091CC50 __asm__("bss_0091CC50");
extern uint32_t bss_0091CC54 __asm__("bss_0091CC54");
extern uint32_t bss_0091CC58 __asm__("bss_0091CC58");
extern uint32_t bss_0091DC70 __asm__("bss_0091DC70");
extern Bss_0091DC74 bss_0091DC74 __asm__("bss_0091DC74");
extern uint32_t bss_0091DC80 __asm__("bss_0091DC80");
extern Bss_0091DC84 bss_0091DC84 __asm__("bss_0091DC84");
extern uint32_t bss_0091DC8C __asm__("bss_0091DC8C");
extern uint32_t bss_0091DC90 __asm__("bss_0091DC90");
extern uint32_t bss_0091DC94 __asm__("bss_0091DC94");
extern uint32_t bss_0091DC98 __asm__("bss_0091DC98");
extern uint32_t bss_0091DC9C __asm__("bss_0091DC9C");
extern Bss_0091DCA0 bss_0091DCA0 __asm__("bss_0091DCA0");
extern uint32_t bss_0091DD80 __asm__("bss_0091DD80");
extern uint8_t bss_0091DD88 __asm__("bss_0091DD88");
extern uint8_t bss_0091DD89 __asm__("bss_0091DD89");
extern Bss_0091DD8A bss_0091DD8A __asm__("bss_0091DD8A");
extern Bss_0091DDC0 bss_0091DDC0 __asm__("bss_0091DDC0");
extern uint32_t bss_0091E01C __asm__("bss_0091E01C");
extern uint32_t bss_0091E020 __asm__("bss_0091E020");
extern uint32_t bss_0091E024 __asm__("bss_0091E024");
extern uint32_t bss_0091E028 __asm__("bss_0091E028");
extern uint32_t bss_0091E02C __asm__("bss_0091E02C");
extern Bss_0091E030 bss_0091E030 __asm__("bss_0091E030");
extern uint32_t bss_0091E038 __asm__("bss_0091E038");
extern uint32_t bss_0091E03C __asm__("bss_0091E03C");
extern uint32_t bss_0091E040 __asm__("bss_0091E040");
extern uint32_t bss_0091E044 __asm__("bss_0091E044");
extern uint32_t bss_0091E048 __asm__("bss_0091E048");
extern uint32_t bss_0091E04C __asm__("bss_0091E04C");
extern uint32_t bss_0091E050 __asm__("bss_0091E050");
extern uint32_t bss_0091E054 __asm__("bss_0091E054");
extern uint32_t bss_0091E058 __asm__("bss_0091E058");
extern uint32_t bss_0091E05C __asm__("bss_0091E05C");
extern uint32_t bss_0091E060 __asm__("bss_0091E060");
extern uint32_t bss_0091E064 __asm__("bss_0091E064");
extern uint32_t bss_0091E07C __asm__("bss_0091E07C");
extern uint32_t bss_0091E080 __asm__("bss_0091E080");
extern uint32_t bss_0091E084 __asm__("bss_0091E084");
extern uint32_t bss_0091E088 __asm__("bss_0091E088");
extern uint32_t bss_0091E08C __asm__("bss_0091E08C");
extern uint32_t bss_0091E090 __asm__("bss_0091E090");
extern uint32_t bss_0091E094 __asm__("bss_0091E094");
extern uint32_t bss_0091E098 __asm__("bss_0091E098");
extern uint32_t bss_0091E0E8 __asm__("bss_0091E0E8");
extern uint32_t bss_0091E0EC __asm__("bss_0091E0EC");
extern uint32_t bss_0091E0F0 __asm__("bss_0091E0F0");
extern uint32_t bss_0091E0F4 __asm__("bss_0091E0F4");
extern uint32_t bss_0091E0F8 __asm__("bss_0091E0F8");
extern uint32_t bss_0091E0FC __asm__("bss_0091E0FC");
extern uint32_t bss_0091E100 __asm__("bss_0091E100");
extern Bss_0091E104 bss_0091E104 __asm__("bss_0091E104");
extern uint32_t bss_0091E120 __asm__("bss_0091E120");
extern uint32_t bss_0091E124 __asm__("bss_0091E124");
extern uint32_t bss_0091E128 __asm__("bss_0091E128");
extern Bss_0091E12C bss_0091E12C __asm__("bss_0091E12C");
extern Bss_009203A0 bss_009203A0 __asm__("bss_009203A0");
extern Bss_009203C8 bss_009203C8 __asm__("bss_009203C8");
extern uint32_t bss_009203F8 __asm__("bss_009203F8");
extern uint32_t bss_00920488 __asm__("bss_00920488");
extern uint32_t bss_0092048C __asm__("bss_0092048C");
extern uint32_t bss_00920490 __asm__("bss_00920490");
extern uint32_t bss_00920494 __asm__("bss_00920494");
extern uint32_t bss_00920498 __asm__("bss_00920498");
extern Bss_0092049C bss_0092049C __asm__("bss_0092049C");
extern uint32_t bss_009204A8 __asm__("bss_009204A8");
extern Bss_009204AC bss_009204AC __asm__("bss_009204AC");
extern uint32_t bss_009204B0 __asm__("bss_009204B0");
extern Bss_009204B4 bss_009204B4 __asm__("bss_009204B4");
extern uint32_t bss_009204BC __asm__("bss_009204BC");
extern Bss_009204C0 bss_009204C0 __asm__("bss_009204C0");
extern uint32_t bss_009204C8 __asm__("bss_009204C8");
extern Bss_009204CC bss_009204CC __asm__("bss_009204CC");
extern uint32_t bss_009204D4 __asm__("bss_009204D4");
extern Bss_009204D8 bss_009204D8 __asm__("bss_009204D8");
extern uint32_t bss_009204FC __asm__("bss_009204FC");
extern Bss_00920500 bss_00920500 __asm__("bss_00920500");
extern uint32_t bss_00920520 __asm__("bss_00920520");
extern uint32_t bss_00920524 __asm__("bss_00920524");
extern uint32_t bss_00920528 __asm__("bss_00920528");
extern Bss_0092052C bss_0092052C __asm__("bss_0092052C");
extern uint32_t bss_00920548 __asm__("bss_00920548");
extern Bss_0092054C bss_0092054C __asm__("bss_0092054C");
extern uint32_t bss_0092056C __asm__("bss_0092056C");
extern uint32_t bss_00920570 __asm__("bss_00920570");
extern uint32_t bss_00920574 __asm__("bss_00920574");
extern Bss_00920578 bss_00920578 __asm__("bss_00920578");
extern uint32_t bss_0092058C __asm__("bss_0092058C");
extern Bss_00920590 bss_00920590 __asm__("bss_00920590");
extern uint32_t bss_00920598 __asm__("bss_00920598");
extern uint32_t bss_0092059C __asm__("bss_0092059C");
extern uint32_t bss_009205A0 __asm__("bss_009205A0");
extern Bss_009205A4 bss_009205A4 __asm__("bss_009205A4");
extern uint32_t bss_009205B4 __asm__("bss_009205B4");
extern uint32_t bss_009205B8 __asm__("bss_009205B8");
extern uint32_t bss_009205BC __asm__("bss_009205BC");
extern uint32_t bss_00920DE0 __asm__("bss_00920DE0");
extern Bss_00920DE4 bss_00920DE4 __asm__("bss_00920DE4");
extern uint32_t bss_00920E28 __asm__("bss_00920E28");
extern uint32_t bss_00920E2C __asm__("bss_00920E2C");
extern uint32_t bss_00920E30 __asm__("bss_00920E30");
extern Bss_00920E34 bss_00920E34 __asm__("bss_00920E34");
extern uint32_t bss_00925984 __asm__("bss_00925984");
extern uint32_t bss_0092C69C __asm__("bss_0092C69C");
extern uint32_t bss_0092C6A0 __asm__("bss_0092C6A0");
extern uint32_t bss_0092C6A4 __asm__("bss_0092C6A4");
extern uint32_t bss_0092C6A8 __asm__("bss_0092C6A8");
extern uint32_t bss_0092C6AC __asm__("bss_0092C6AC");
extern uint32_t bss_0092C6B0 __asm__("bss_0092C6B0");
extern uint32_t bss_0092C6B4 __asm__("bss_0092C6B4");
extern uint32_t bss_0092C6B8 __asm__("bss_0092C6B8");
extern uint32_t bss_0092C6BC __asm__("bss_0092C6BC");
extern uint32_t bss_0092C6C0 __asm__("bss_0092C6C0");
extern uint32_t bss_0092C6C4 __asm__("bss_0092C6C4");
extern uint32_t bss_0092C6C8 __asm__("bss_0092C6C8");

// The same objects as bytes, for NFS_AT: an address of the object and
// nothing said of its type, as the address was before it had a name.
// A file names an object one way or the other, never both: two
// declarations of one symbol are two objects to GCC.
namespace raw {
extern unsigned char sequencerNoStepDuration[] __asm__("sequencerNoStepDuration");
extern unsigned char rdata_00890BE0[] __asm__("rdata_00890BE0");
extern unsigned char rdata_00890C24[] __asm__("rdata_00890C24");
extern unsigned char rdata_00890C30[] __asm__("rdata_00890C30");
extern unsigned char rdata_00890C48[] __asm__("rdata_00890C48");
extern unsigned char rdata_00890C58[] __asm__("rdata_00890C58");
extern unsigned char rdata_00890C6C[] __asm__("rdata_00890C6C");
extern unsigned char rdata_00890C80[] __asm__("rdata_00890C80");
extern unsigned char rdata_00890C90[] __asm__("rdata_00890C90");
extern unsigned char rdata_00890C9C[] __asm__("rdata_00890C9C");
extern unsigned char rdata_00890CB0[] __asm__("rdata_00890CB0");
extern unsigned char rdata_00890CC0[] __asm__("rdata_00890CC0");
extern unsigned char rdata_00890D98[] __asm__("rdata_00890D98");
extern unsigned char rdata_00890E0C[] __asm__("rdata_00890E0C");
extern unsigned char rdata_00891228[] __asm__("rdata_00891228");
extern unsigned char rdata_00892EA0[] __asm__("rdata_00892EA0");
extern unsigned char rdata_00892EB8[] __asm__("rdata_00892EB8");
extern unsigned char rdata_00892ECC[] __asm__("rdata_00892ECC");
extern unsigned char rdata_00892ED8[] __asm__("rdata_00892ED8");
extern unsigned char rdata_00892EE8[] __asm__("rdata_00892EE8");
extern unsigned char rdata_00894AF8[] __asm__("rdata_00894AF8");
extern unsigned char rdata_00894B0C[] __asm__("rdata_00894B0C");
extern unsigned char rdata_00894B2C[] __asm__("rdata_00894B2C");
extern unsigned char rdata_00895FFC[] __asm__("rdata_00895FFC");
extern unsigned char rdata_00896008[] __asm__("rdata_00896008");
extern unsigned char rdata_00896018[] __asm__("rdata_00896018");
extern unsigned char rdata_00896024[] __asm__("rdata_00896024");
extern unsigned char rdata_00896030[] __asm__("rdata_00896030");
extern unsigned char rdata_00896814[] __asm__("rdata_00896814");
extern unsigned char rdata_00896BC4[] __asm__("rdata_00896BC4");
extern unsigned char rdata_00896BDC[] __asm__("rdata_00896BDC");
extern unsigned char rdata_00896DA8[] __asm__("rdata_00896DA8");
extern unsigned char rdata_008983D4[] __asm__("rdata_008983D4");
extern unsigned char rdata_0089B110[] __asm__("rdata_0089B110");
extern unsigned char rdata_0089B174[] __asm__("rdata_0089B174");
extern unsigned char rdata_008A0664[] __asm__("rdata_008A0664");
extern unsigned char rdata_008A0688[] __asm__("rdata_008A0688");
extern unsigned char rdata_008A06A0[] __asm__("rdata_008A06A0");
extern unsigned char rdata_008A06BC[] __asm__("rdata_008A06BC");
extern unsigned char rdata_008A34C0[] __asm__("rdata_008A34C0");
extern unsigned char rdata_008A381C[] __asm__("rdata_008A381C");
extern unsigned char rdata_008A3844[] __asm__("rdata_008A3844");
extern unsigned char rdata_008A3854[] __asm__("rdata_008A3854");
extern unsigned char rdata_008A3864[] __asm__("rdata_008A3864");
extern unsigned char rdata_008A3880[] __asm__("rdata_008A3880");
extern unsigned char rdata_008A388C[] __asm__("rdata_008A388C");
extern unsigned char rdata_008A3898[] __asm__("rdata_008A3898");
extern unsigned char rdata_008A38A8[] __asm__("rdata_008A38A8");
extern unsigned char rdata_008A38C0[] __asm__("rdata_008A38C0");
extern unsigned char rdata_008A38D8[] __asm__("rdata_008A38D8");
extern unsigned char rdata_008A393C[] __asm__("rdata_008A393C");
extern unsigned char rdata_008A3958[] __asm__("rdata_008A3958");
extern unsigned char rdata_008A396C[] __asm__("rdata_008A396C");
extern unsigned char rdata_008A3990[] __asm__("rdata_008A3990");
extern unsigned char rdata_008A3D30[] __asm__("rdata_008A3D30");
extern unsigned char rdata_008A3D40[] __asm__("rdata_008A3D40");
extern unsigned char rdata_008A3D54[] __asm__("rdata_008A3D54");
extern unsigned char rdata_008A3D6C[] __asm__("rdata_008A3D6C");
extern unsigned char rdata_008A3D80[] __asm__("rdata_008A3D80");
extern unsigned char rdata_008A3D98[] __asm__("rdata_008A3D98");
extern unsigned char rdata_008A569C[] __asm__("rdata_008A569C");
extern unsigned char rdata_008A56B2[] __asm__("rdata_008A56B2");
extern unsigned char rdata_008A5AA8[] __asm__("rdata_008A5AA8");
extern unsigned char rdata_008A5AB8[] __asm__("rdata_008A5AB8");
extern unsigned char rdata_008A5ACC[] __asm__("rdata_008A5ACC");
extern unsigned char rdata_008A5ADC[] __asm__("rdata_008A5ADC");
extern unsigned char rdata_008A5AF4[] __asm__("rdata_008A5AF4");
extern unsigned char rdata_008A5B10[] __asm__("rdata_008A5B10");
extern unsigned char rdata_008A5B2C[] __asm__("rdata_008A5B2C");
extern unsigned char rdata_008A5B44[] __asm__("rdata_008A5B44");
extern unsigned char rdata_008A5B5C[] __asm__("rdata_008A5B5C");
extern unsigned char rdata_008A5B74[] __asm__("rdata_008A5B74");
extern unsigned char rdata_008A5B8C[] __asm__("rdata_008A5B8C");
extern unsigned char rdata_008A5BA4[] __asm__("rdata_008A5BA4");
extern unsigned char rdata_008A5BBC[] __asm__("rdata_008A5BBC");
extern unsigned char rdata_008A5BD4[] __asm__("rdata_008A5BD4");
extern unsigned char rdata_008A5BEC[] __asm__("rdata_008A5BEC");
extern unsigned char rdata_008A5C04[] __asm__("rdata_008A5C04");
extern unsigned char rdata_008A5C1C[] __asm__("rdata_008A5C1C");
extern unsigned char rdata_008A5C34[] __asm__("rdata_008A5C34");
extern unsigned char rdata_008A5C4C[] __asm__("rdata_008A5C4C");
extern unsigned char rdata_008A5C68[] __asm__("rdata_008A5C68");
extern unsigned char rdata_008A5C84[] __asm__("rdata_008A5C84");
extern unsigned char rdata_008A5CA0[] __asm__("rdata_008A5CA0");
extern unsigned char rdata_008A5CBC[] __asm__("rdata_008A5CBC");
extern unsigned char rdata_008A5CD4[] __asm__("rdata_008A5CD4");
extern unsigned char rdata_008A5CE8[] __asm__("rdata_008A5CE8");
extern unsigned char rdata_008A5D00[] __asm__("rdata_008A5D00");
extern unsigned char rdata_008A5D14[] __asm__("rdata_008A5D14");
extern unsigned char rdata_008A5D2C[] __asm__("rdata_008A5D2C");
extern unsigned char rdata_008A5D44[] __asm__("rdata_008A5D44");
extern unsigned char rdata_008A5D58[] __asm__("rdata_008A5D58");
extern unsigned char rdata_008A5D6C[] __asm__("rdata_008A5D6C");
extern unsigned char rdata_008A5D84[] __asm__("rdata_008A5D84");
extern unsigned char rdata_008A5D9C[] __asm__("rdata_008A5D9C");
extern unsigned char rdata_008A5DB4[] __asm__("rdata_008A5DB4");
extern unsigned char rdata_008A5DCC[] __asm__("rdata_008A5DCC");
extern unsigned char rdata_008A5DE0[] __asm__("rdata_008A5DE0");
extern unsigned char rdata_008A5DF4[] __asm__("rdata_008A5DF4");
extern unsigned char rdata_008A5E04[] __asm__("rdata_008A5E04");
extern unsigned char rdata_008A5E18[] __asm__("rdata_008A5E18");
extern unsigned char rdata_008A5E2C[] __asm__("rdata_008A5E2C");
extern unsigned char rdata_008A5E3C[] __asm__("rdata_008A5E3C");
extern unsigned char rdata_008A5E4C[] __asm__("rdata_008A5E4C");
extern unsigned char rdata_008A5E5C[] __asm__("rdata_008A5E5C");
extern unsigned char rdata_008A5E70[] __asm__("rdata_008A5E70");
extern unsigned char rdata_008A5E8C[] __asm__("rdata_008A5E8C");
extern unsigned char rdata_008A5EA4[] __asm__("rdata_008A5EA4");
extern unsigned char rdata_008A5EB4[] __asm__("rdata_008A5EB4");
extern unsigned char rdata_008A5EC4[] __asm__("rdata_008A5EC4");
extern unsigned char rdata_008A5ED4[] __asm__("rdata_008A5ED4");
extern unsigned char rdata_008A5EE4[] __asm__("rdata_008A5EE4");
extern unsigned char rdata_008A5EF4[] __asm__("rdata_008A5EF4");
extern unsigned char rdata_008A5F04[] __asm__("rdata_008A5F04");
extern unsigned char rdata_008A5F1C[] __asm__("rdata_008A5F1C");
extern unsigned char rdata_008A5F30[] __asm__("rdata_008A5F30");
extern unsigned char rdata_008A5F40[] __asm__("rdata_008A5F40");
extern unsigned char rdata_008A5F50[] __asm__("rdata_008A5F50");
extern unsigned char rdata_008A5F68[] __asm__("rdata_008A5F68");
extern unsigned char rdata_008A5F7C[] __asm__("rdata_008A5F7C");
extern unsigned char rdata_008A5F9C[] __asm__("rdata_008A5F9C");
extern unsigned char rdata_008A5FB8[] __asm__("rdata_008A5FB8");
extern unsigned char rdata_008A5FD4[] __asm__("rdata_008A5FD4");
extern unsigned char rdata_008A5FEC[] __asm__("rdata_008A5FEC");
extern unsigned char rdata_008A6000[] __asm__("rdata_008A6000");
extern unsigned char rdata_008A601C[] __asm__("rdata_008A601C");
extern unsigned char rdata_008A6034[] __asm__("rdata_008A6034");
extern unsigned char rdata_008A6048[] __asm__("rdata_008A6048");
extern unsigned char rdata_008A6060[] __asm__("rdata_008A6060");
extern unsigned char rdata_008A6074[] __asm__("rdata_008A6074");
extern unsigned char rdata_008A6090[] __asm__("rdata_008A6090");
extern unsigned char rdata_008A60A8[] __asm__("rdata_008A60A8");
extern unsigned char rdata_008A60C0[] __asm__("rdata_008A60C0");
extern unsigned char rdata_008A60D8[] __asm__("rdata_008A60D8");
extern unsigned char rdata_008A60F0[] __asm__("rdata_008A60F0");
extern unsigned char rdata_008A6108[] __asm__("rdata_008A6108");
extern unsigned char rdata_008A6120[] __asm__("rdata_008A6120");
extern unsigned char rdata_008A6134[] __asm__("rdata_008A6134");
extern unsigned char rdata_008A614C[] __asm__("rdata_008A614C");
extern unsigned char rdata_008A6168[] __asm__("rdata_008A6168");
extern unsigned char rdata_008A6184[] __asm__("rdata_008A6184");
extern unsigned char rdata_008A619C[] __asm__("rdata_008A619C");
extern unsigned char rdata_008A61B4[] __asm__("rdata_008A61B4");
extern unsigned char rdata_008A61D0[] __asm__("rdata_008A61D0");
extern unsigned char rdata_008A61E8[] __asm__("rdata_008A61E8");
extern unsigned char rdata_008A6200[] __asm__("rdata_008A6200");
extern unsigned char rdata_008A6218[] __asm__("rdata_008A6218");
extern unsigned char rdata_008A622C[] __asm__("rdata_008A622C");
extern unsigned char rdata_008A62D8[] __asm__("rdata_008A62D8");
extern unsigned char rdata_008A62F0[] __asm__("rdata_008A62F0");
extern unsigned char rdata_008A6308[] __asm__("rdata_008A6308");
extern unsigned char rdata_008A6320[] __asm__("rdata_008A6320");
extern unsigned char rdata_008A6338[] __asm__("rdata_008A6338");
extern unsigned char rdata_008A6350[] __asm__("rdata_008A6350");
extern unsigned char rdata_008A6368[] __asm__("rdata_008A6368");
extern unsigned char rdata_008A6380[] __asm__("rdata_008A6380");
extern unsigned char rdata_008A6398[] __asm__("rdata_008A6398");
extern unsigned char rdata_008A63B0[] __asm__("rdata_008A63B0");
extern unsigned char rdata_008A63CC[] __asm__("rdata_008A63CC");
extern unsigned char rdata_008A63E4[] __asm__("rdata_008A63E4");
extern unsigned char rdata_008A63FC[] __asm__("rdata_008A63FC");
extern unsigned char rdata_008A6414[] __asm__("rdata_008A6414");
extern unsigned char rdata_008A642C[] __asm__("rdata_008A642C");
extern unsigned char rdata_008A6444[] __asm__("rdata_008A6444");
extern unsigned char rdata_008A6458[] __asm__("rdata_008A6458");
extern unsigned char rdata_008A6470[] __asm__("rdata_008A6470");
extern unsigned char rdata_008A6484[] __asm__("rdata_008A6484");
extern unsigned char rdata_008A6498[] __asm__("rdata_008A6498");
extern unsigned char rdata_008A64AC[] __asm__("rdata_008A64AC");
extern unsigned char rdata_008A64C4[] __asm__("rdata_008A64C4");
extern unsigned char rdata_008A64DC[] __asm__("rdata_008A64DC");
extern unsigned char rdata_008A64F4[] __asm__("rdata_008A64F4");
extern unsigned char rdata_008A6508[] __asm__("rdata_008A6508");
extern unsigned char rdata_008A651C[] __asm__("rdata_008A651C");
extern unsigned char rdata_008A6534[] __asm__("rdata_008A6534");
extern unsigned char rdata_008A654C[] __asm__("rdata_008A654C");
extern unsigned char rdata_008A6564[] __asm__("rdata_008A6564");
extern unsigned char rdata_008A657C[] __asm__("rdata_008A657C");
extern unsigned char rdata_008A658C[] __asm__("rdata_008A658C");
extern unsigned char rdata_008A659C[] __asm__("rdata_008A659C");
extern unsigned char rdata_008A65B0[] __asm__("rdata_008A65B0");
extern unsigned char rdata_008A65C4[] __asm__("rdata_008A65C4");
extern unsigned char rdata_008A65D4[] __asm__("rdata_008A65D4");
extern unsigned char rdata_008A65EC[] __asm__("rdata_008A65EC");
extern unsigned char rdata_008A6600[] __asm__("rdata_008A6600");
extern unsigned char rdata_008A6618[] __asm__("rdata_008A6618");
extern unsigned char rdata_008A6630[] __asm__("rdata_008A6630");
extern unsigned char rdata_008A6644[] __asm__("rdata_008A6644");
extern unsigned char rdata_008A6654[] __asm__("rdata_008A6654");
extern unsigned char rdata_008A666C[] __asm__("rdata_008A666C");
extern unsigned char rdata_008A6680[] __asm__("rdata_008A6680");
extern unsigned char rdata_008A6698[] __asm__("rdata_008A6698");
extern unsigned char rdata_008A66B0[] __asm__("rdata_008A66B0");
extern unsigned char rdata_008A6708[] __asm__("rdata_008A6708");
extern unsigned char rdata_008A684C[] __asm__("rdata_008A684C");
extern unsigned char rdata_008A6930[] __asm__("rdata_008A6930");
extern unsigned char rdata_008A69AC[] __asm__("rdata_008A69AC");
extern unsigned char rdata_008A69C8[] __asm__("rdata_008A69C8");
extern unsigned char rdata_008A6A14[] __asm__("rdata_008A6A14");
extern unsigned char rdata_008A6A2C[] __asm__("rdata_008A6A2C");
extern unsigned char rdata_008A6A44[] __asm__("rdata_008A6A44");
extern unsigned char rdata_008A6A64[] __asm__("rdata_008A6A64");
extern unsigned char rdata_008A6A94[] __asm__("rdata_008A6A94");
extern unsigned char rdata_008A6AAC[] __asm__("rdata_008A6AAC");
extern unsigned char rdata_008A6AC8[] __asm__("rdata_008A6AC8");
extern unsigned char rdata_008A6B00[] __asm__("rdata_008A6B00");
extern unsigned char rdata_008A6B24[] __asm__("rdata_008A6B24");
extern unsigned char rdata_008A6B38[] __asm__("rdata_008A6B38");
extern unsigned char rdata_008A6B98[] __asm__("rdata_008A6B98");
extern unsigned char rdata_008A6BB8[] __asm__("rdata_008A6BB8");
extern unsigned char rdata_008A6C4C[] __asm__("rdata_008A6C4C");
extern unsigned char rdata_008A6C5C[] __asm__("rdata_008A6C5C");
extern unsigned char rdata_008A6C74[] __asm__("rdata_008A6C74");
extern unsigned char rdata_008A6C90[] __asm__("rdata_008A6C90");
extern unsigned char rdata_008A6D0C[] __asm__("rdata_008A6D0C");
extern unsigned char rdata_008A6D78[] __asm__("rdata_008A6D78");
extern unsigned char rdata_008A6E64[] __asm__("rdata_008A6E64");
extern unsigned char rdata_008A6EE8[] __asm__("rdata_008A6EE8");
extern unsigned char rdata_008A6F00[] __asm__("rdata_008A6F00");
extern unsigned char rdata_008A6FCC[] __asm__("rdata_008A6FCC");
extern unsigned char rdata_008A6FE4[] __asm__("rdata_008A6FE4");
extern unsigned char rdata_008A70B4[] __asm__("rdata_008A70B4");
extern unsigned char rdata_008A71D4[] __asm__("rdata_008A71D4");
extern unsigned char rdata_008A7270[] __asm__("rdata_008A7270");
extern unsigned char rdata_008A729C[] __asm__("rdata_008A729C");
extern unsigned char rdata_008A72B4[] __asm__("rdata_008A72B4");
extern unsigned char rdata_008A7334[] __asm__("rdata_008A7334");
extern unsigned char rdata_008A7354[] __asm__("rdata_008A7354");
extern unsigned char rdata_008A73A8[] __asm__("rdata_008A73A8");
extern unsigned char rdata_008A73D0[] __asm__("rdata_008A73D0");
extern unsigned char rdata_008A7418[] __asm__("rdata_008A7418");
extern unsigned char rdata_008A7438[] __asm__("rdata_008A7438");
extern unsigned char rdata_008A7454[] __asm__("rdata_008A7454");
extern unsigned char rdata_008A74E8[] __asm__("rdata_008A74E8");
extern unsigned char rdata_008A7534[] __asm__("rdata_008A7534");
extern unsigned char rdata_008A763C[] __asm__("rdata_008A763C");
extern unsigned char rdata_008A7690[] __asm__("rdata_008A7690");
extern unsigned char rdata_008A76AC[] __asm__("rdata_008A76AC");
extern unsigned char rdata_008A7720[] __asm__("rdata_008A7720");
extern unsigned char rdata_008A7770[] __asm__("rdata_008A7770");
extern unsigned char rdata_008A7784[] __asm__("rdata_008A7784");
extern unsigned char rdata_008A77B0[] __asm__("rdata_008A77B0");
extern unsigned char rdata_008A77B8[] __asm__("rdata_008A77B8");
extern unsigned char rdata_008A77D0[] __asm__("rdata_008A77D0");
extern unsigned char rdata_008A77E8[] __asm__("rdata_008A77E8");
extern unsigned char rdata_008A7820[] __asm__("rdata_008A7820");
extern unsigned char rdata_008A7874[] __asm__("rdata_008A7874");
extern unsigned char rdata_008A7898[] __asm__("rdata_008A7898");
extern unsigned char rdata_008A78CC[] __asm__("rdata_008A78CC");
extern unsigned char rdata_008A78D4[] __asm__("rdata_008A78D4");
extern unsigned char rdata_008A78F8[] __asm__("rdata_008A78F8");
extern unsigned char rdata_008A7908[] __asm__("rdata_008A7908");
extern unsigned char rdata_008A7938[] __asm__("rdata_008A7938");
extern unsigned char rdata_008A7974[] __asm__("rdata_008A7974");
extern unsigned char rdata_008A79F4[] __asm__("rdata_008A79F4");
extern unsigned char rdata_008A7A1C[] __asm__("rdata_008A7A1C");
extern unsigned char rdata_008A7E78[] __asm__("rdata_008A7E78");
extern unsigned char rdata_008A9418[] __asm__("rdata_008A9418");
extern unsigned char rdata_008A9424[] __asm__("rdata_008A9424");
extern unsigned char rdata_008A9434[] __asm__("rdata_008A9434");
extern unsigned char rdata_008A9444[] __asm__("rdata_008A9444");
extern unsigned char rdata_008A9458[] __asm__("rdata_008A9458");
extern unsigned char rdata_008A9468[] __asm__("rdata_008A9468");
extern unsigned char data_008F61C8[] __asm__("data_008F61C8");
extern unsigned char data_008F6450[] __asm__("data_008F6450");
extern unsigned char data_008F66D0[] __asm__("data_008F66D0");
extern unsigned char data_008F6728[] __asm__("data_008F6728");
extern unsigned char data_008F672C[] __asm__("data_008F672C");
extern unsigned char data_008F7DCC[] __asm__("data_008F7DCC");
extern unsigned char data_00901ACC[] __asm__("data_00901ACC");
extern unsigned char data_00901AD0[] __asm__("data_00901AD0");
extern unsigned char data_00901AEC[] __asm__("data_00901AEC");
extern unsigned char data_0090D8F8[] __asm__("data_0090D8F8");
extern unsigned char data_0090D8FC[] __asm__("data_0090D8FC");
extern unsigned char data_0090D900[] __asm__("data_0090D900");
extern unsigned char data_0090D904[] __asm__("data_0090D904");
extern unsigned char data_0090D908[] __asm__("data_0090D908");
extern unsigned char data_0090D90C[] __asm__("data_0090D90C");
extern unsigned char data_0090D910[] __asm__("data_0090D910");
extern unsigned char data_0090D914[] __asm__("data_0090D914");
extern unsigned char data_0090D918[] __asm__("data_0090D918");
extern unsigned char data_0090D91C[] __asm__("data_0090D91C");
extern unsigned char data_0090D920[] __asm__("data_0090D920");
extern unsigned char data_0090D924[] __asm__("data_0090D924");
extern unsigned char data_0090D928[] __asm__("data_0090D928");
extern unsigned char data_0090D92C[] __asm__("data_0090D92C");
extern unsigned char data_0090D930[] __asm__("data_0090D930");
extern unsigned char data_0090D934[] __asm__("data_0090D934");
extern unsigned char data_0090D938[] __asm__("data_0090D938");
extern unsigned char data_0090D93C[] __asm__("data_0090D93C");
extern unsigned char data_0090D940[] __asm__("data_0090D940");
extern unsigned char data_0090D944[] __asm__("data_0090D944");
extern unsigned char data_0090D948[] __asm__("data_0090D948");
extern unsigned char data_0090D94C[] __asm__("data_0090D94C");
extern unsigned char data_0090D950[] __asm__("data_0090D950");
extern unsigned char data_0090D954[] __asm__("data_0090D954");
extern unsigned char data_0090D958[] __asm__("data_0090D958");
extern unsigned char data_0090D95C[] __asm__("data_0090D95C");
extern unsigned char data_0090D960[] __asm__("data_0090D960");
extern unsigned char data_0090D964[] __asm__("data_0090D964");
extern unsigned char data_0090D968[] __asm__("data_0090D968");
extern unsigned char data_0090D96C[] __asm__("data_0090D96C");
extern unsigned char bss_00911214[] __asm__("bss_00911214");
extern unsigned char bss_00911218[] __asm__("bss_00911218");
extern unsigned char bss_0091121C[] __asm__("bss_0091121C");
extern unsigned char bss_00911220[] __asm__("bss_00911220");
extern unsigned char bss_00911224[] __asm__("bss_00911224");
extern unsigned char bss_00911228[] __asm__("bss_00911228");
extern unsigned char bss_0091122C[] __asm__("bss_0091122C");
extern unsigned char bss_00911230[] __asm__("bss_00911230");
extern unsigned char bss_00913BEC[] __asm__("bss_00913BEC");
extern unsigned char bss_00913BF0[] __asm__("bss_00913BF0");
extern unsigned char bss_00913C1C[] __asm__("bss_00913C1C");
extern unsigned char bss_00913C20[] __asm__("bss_00913C20");
extern unsigned char bss_00913C24[] __asm__("bss_00913C24");
extern unsigned char bss_00913C28[] __asm__("bss_00913C28");
extern unsigned char bss_00913C2C[] __asm__("bss_00913C2C");
extern unsigned char bss_00913C30[] __asm__("bss_00913C30");
extern unsigned char bss_00913C34[] __asm__("bss_00913C34");
extern unsigned char bss_00913C38[] __asm__("bss_00913C38");
extern unsigned char bss_00914AA0[] __asm__("bss_00914AA0");
extern unsigned char bss_00914AA4[] __asm__("bss_00914AA4");
extern unsigned char bss_00915FF8[] __asm__("bss_00915FF8");
extern unsigned char bss_0091CC4C[] __asm__("bss_0091CC4C");
extern unsigned char bss_0091CC50[] __asm__("bss_0091CC50");
extern unsigned char bss_0091CC54[] __asm__("bss_0091CC54");
extern unsigned char bss_0091CC58[] __asm__("bss_0091CC58");
extern unsigned char bss_0091DC70[] __asm__("bss_0091DC70");
extern unsigned char bss_0091DC74[] __asm__("bss_0091DC74");
extern unsigned char bss_0091DC80[] __asm__("bss_0091DC80");
extern unsigned char bss_0091DC84[] __asm__("bss_0091DC84");
extern unsigned char bss_0091DC8C[] __asm__("bss_0091DC8C");
extern unsigned char bss_0091DC90[] __asm__("bss_0091DC90");
extern unsigned char bss_0091DC94[] __asm__("bss_0091DC94");
extern unsigned char bss_0091DC98[] __asm__("bss_0091DC98");
extern unsigned char bss_0091DC9C[] __asm__("bss_0091DC9C");
extern unsigned char bss_0091DCA0[] __asm__("bss_0091DCA0");
extern unsigned char bss_0091DD80[] __asm__("bss_0091DD80");
extern unsigned char bss_0091DD88[] __asm__("bss_0091DD88");
extern unsigned char bss_0091DD89[] __asm__("bss_0091DD89");
extern unsigned char bss_0091DD8A[] __asm__("bss_0091DD8A");
extern unsigned char bss_0091DDC0[] __asm__("bss_0091DDC0");
extern unsigned char bss_0091E01C[] __asm__("bss_0091E01C");
extern unsigned char bss_0091E020[] __asm__("bss_0091E020");
extern unsigned char bss_0091E024[] __asm__("bss_0091E024");
extern unsigned char bss_0091E028[] __asm__("bss_0091E028");
extern unsigned char bss_0091E02C[] __asm__("bss_0091E02C");
extern unsigned char bss_0091E030[] __asm__("bss_0091E030");
extern unsigned char bss_0091E038[] __asm__("bss_0091E038");
extern unsigned char bss_0091E03C[] __asm__("bss_0091E03C");
extern unsigned char bss_0091E040[] __asm__("bss_0091E040");
extern unsigned char bss_0091E044[] __asm__("bss_0091E044");
extern unsigned char bss_0091E048[] __asm__("bss_0091E048");
extern unsigned char bss_0091E04C[] __asm__("bss_0091E04C");
extern unsigned char bss_0091E050[] __asm__("bss_0091E050");
extern unsigned char bss_0091E054[] __asm__("bss_0091E054");
extern unsigned char bss_0091E058[] __asm__("bss_0091E058");
extern unsigned char bss_0091E05C[] __asm__("bss_0091E05C");
extern unsigned char bss_0091E060[] __asm__("bss_0091E060");
extern unsigned char bss_0091E064[] __asm__("bss_0091E064");
extern unsigned char bss_0091E07C[] __asm__("bss_0091E07C");
extern unsigned char bss_0091E080[] __asm__("bss_0091E080");
extern unsigned char bss_0091E084[] __asm__("bss_0091E084");
extern unsigned char bss_0091E088[] __asm__("bss_0091E088");
extern unsigned char bss_0091E08C[] __asm__("bss_0091E08C");
extern unsigned char bss_0091E090[] __asm__("bss_0091E090");
extern unsigned char bss_0091E094[] __asm__("bss_0091E094");
extern unsigned char bss_0091E098[] __asm__("bss_0091E098");
extern unsigned char bss_0091E0E8[] __asm__("bss_0091E0E8");
extern unsigned char bss_0091E0EC[] __asm__("bss_0091E0EC");
extern unsigned char bss_0091E0F0[] __asm__("bss_0091E0F0");
extern unsigned char bss_0091E0F4[] __asm__("bss_0091E0F4");
extern unsigned char bss_0091E0F8[] __asm__("bss_0091E0F8");
extern unsigned char bss_0091E0FC[] __asm__("bss_0091E0FC");
extern unsigned char bss_0091E100[] __asm__("bss_0091E100");
extern unsigned char bss_0091E104[] __asm__("bss_0091E104");
extern unsigned char bss_0091E120[] __asm__("bss_0091E120");
extern unsigned char bss_0091E124[] __asm__("bss_0091E124");
extern unsigned char bss_0091E128[] __asm__("bss_0091E128");
extern unsigned char bss_0091E12C[] __asm__("bss_0091E12C");
extern unsigned char bss_009203A0[] __asm__("bss_009203A0");
extern unsigned char bss_009203C8[] __asm__("bss_009203C8");
extern unsigned char bss_009203F8[] __asm__("bss_009203F8");
extern unsigned char bss_00920488[] __asm__("bss_00920488");
extern unsigned char bss_0092048C[] __asm__("bss_0092048C");
extern unsigned char bss_00920490[] __asm__("bss_00920490");
extern unsigned char bss_00920494[] __asm__("bss_00920494");
extern unsigned char bss_00920498[] __asm__("bss_00920498");
extern unsigned char bss_0092049C[] __asm__("bss_0092049C");
extern unsigned char bss_009204A8[] __asm__("bss_009204A8");
extern unsigned char bss_009204AC[] __asm__("bss_009204AC");
extern unsigned char bss_009204B0[] __asm__("bss_009204B0");
extern unsigned char bss_009204B4[] __asm__("bss_009204B4");
extern unsigned char bss_009204BC[] __asm__("bss_009204BC");
extern unsigned char bss_009204C0[] __asm__("bss_009204C0");
extern unsigned char bss_009204C8[] __asm__("bss_009204C8");
extern unsigned char bss_009204CC[] __asm__("bss_009204CC");
extern unsigned char bss_009204D4[] __asm__("bss_009204D4");
extern unsigned char bss_009204D8[] __asm__("bss_009204D8");
extern unsigned char bss_009204FC[] __asm__("bss_009204FC");
extern unsigned char bss_00920500[] __asm__("bss_00920500");
extern unsigned char bss_00920520[] __asm__("bss_00920520");
extern unsigned char bss_00920524[] __asm__("bss_00920524");
extern unsigned char bss_00920528[] __asm__("bss_00920528");
extern unsigned char bss_0092052C[] __asm__("bss_0092052C");
extern unsigned char bss_00920548[] __asm__("bss_00920548");
extern unsigned char bss_0092054C[] __asm__("bss_0092054C");
extern unsigned char bss_0092056C[] __asm__("bss_0092056C");
extern unsigned char bss_00920570[] __asm__("bss_00920570");
extern unsigned char bss_00920574[] __asm__("bss_00920574");
extern unsigned char bss_00920578[] __asm__("bss_00920578");
extern unsigned char bss_0092058C[] __asm__("bss_0092058C");
extern unsigned char bss_00920590[] __asm__("bss_00920590");
extern unsigned char bss_00920598[] __asm__("bss_00920598");
extern unsigned char bss_0092059C[] __asm__("bss_0092059C");
extern unsigned char bss_009205A0[] __asm__("bss_009205A0");
extern unsigned char bss_009205A4[] __asm__("bss_009205A4");
extern unsigned char bss_009205B4[] __asm__("bss_009205B4");
extern unsigned char bss_009205B8[] __asm__("bss_009205B8");
extern unsigned char bss_009205BC[] __asm__("bss_009205BC");
extern unsigned char bss_00920DE0[] __asm__("bss_00920DE0");
extern unsigned char bss_00920DE4[] __asm__("bss_00920DE4");
extern unsigned char bss_00920E28[] __asm__("bss_00920E28");
extern unsigned char bss_00920E2C[] __asm__("bss_00920E2C");
extern unsigned char bss_00920E30[] __asm__("bss_00920E30");
extern unsigned char bss_00920E34[] __asm__("bss_00920E34");
extern unsigned char bss_00925984[] __asm__("bss_00925984");
extern unsigned char bss_0092C69C[] __asm__("bss_0092C69C");
extern unsigned char bss_0092C6A0[] __asm__("bss_0092C6A0");
extern unsigned char bss_0092C6A4[] __asm__("bss_0092C6A4");
extern unsigned char bss_0092C6A8[] __asm__("bss_0092C6A8");
extern unsigned char bss_0092C6AC[] __asm__("bss_0092C6AC");
extern unsigned char bss_0092C6B0[] __asm__("bss_0092C6B0");
extern unsigned char bss_0092C6B4[] __asm__("bss_0092C6B4");
extern unsigned char bss_0092C6B8[] __asm__("bss_0092C6B8");
extern unsigned char bss_0092C6BC[] __asm__("bss_0092C6BC");
extern unsigned char bss_0092C6C0[] __asm__("bss_0092C6C0");
extern unsigned char bss_0092C6C4[] __asm__("bss_0092C6C4");
extern unsigned char bss_0092C6C8[] __asm__("bss_0092C6C8");
}  // namespace raw

// The original's address of each label: the label is the address.
namespace at {
inline constexpr unsigned sequencerNoStepDuration = 0x008F5964u;
inline constexpr unsigned rdata_00890BE0 = 0x00890BE0u;
inline constexpr unsigned rdata_00890C24 = 0x00890C24u;
inline constexpr unsigned rdata_00890C30 = 0x00890C30u;
inline constexpr unsigned rdata_00890C48 = 0x00890C48u;
inline constexpr unsigned rdata_00890C58 = 0x00890C58u;
inline constexpr unsigned rdata_00890C6C = 0x00890C6Cu;
inline constexpr unsigned rdata_00890C80 = 0x00890C80u;
inline constexpr unsigned rdata_00890C90 = 0x00890C90u;
inline constexpr unsigned rdata_00890C9C = 0x00890C9Cu;
inline constexpr unsigned rdata_00890CB0 = 0x00890CB0u;
inline constexpr unsigned rdata_00890CC0 = 0x00890CC0u;
inline constexpr unsigned rdata_00890D98 = 0x00890D98u;
inline constexpr unsigned rdata_00890E0C = 0x00890E0Cu;
inline constexpr unsigned rdata_00891228 = 0x00891228u;
inline constexpr unsigned rdata_00892EA0 = 0x00892EA0u;
inline constexpr unsigned rdata_00892EB8 = 0x00892EB8u;
inline constexpr unsigned rdata_00892ECC = 0x00892ECCu;
inline constexpr unsigned rdata_00892ED8 = 0x00892ED8u;
inline constexpr unsigned rdata_00892EE8 = 0x00892EE8u;
inline constexpr unsigned rdata_00894AF8 = 0x00894AF8u;
inline constexpr unsigned rdata_00894B0C = 0x00894B0Cu;
inline constexpr unsigned rdata_00894B2C = 0x00894B2Cu;
inline constexpr unsigned rdata_00895FFC = 0x00895FFCu;
inline constexpr unsigned rdata_00896008 = 0x00896008u;
inline constexpr unsigned rdata_00896018 = 0x00896018u;
inline constexpr unsigned rdata_00896024 = 0x00896024u;
inline constexpr unsigned rdata_00896030 = 0x00896030u;
inline constexpr unsigned rdata_00896814 = 0x00896814u;
inline constexpr unsigned rdata_00896BC4 = 0x00896BC4u;
inline constexpr unsigned rdata_00896BDC = 0x00896BDCu;
inline constexpr unsigned rdata_00896DA8 = 0x00896DA8u;
inline constexpr unsigned rdata_008983D4 = 0x008983D4u;
inline constexpr unsigned rdata_0089B110 = 0x0089B110u;
inline constexpr unsigned rdata_0089B174 = 0x0089B174u;
inline constexpr unsigned rdata_008A0664 = 0x008A0664u;
inline constexpr unsigned rdata_008A0688 = 0x008A0688u;
inline constexpr unsigned rdata_008A06A0 = 0x008A06A0u;
inline constexpr unsigned rdata_008A06BC = 0x008A06BCu;
inline constexpr unsigned rdata_008A34C0 = 0x008A34C0u;
inline constexpr unsigned rdata_008A381C = 0x008A381Cu;
inline constexpr unsigned rdata_008A3844 = 0x008A3844u;
inline constexpr unsigned rdata_008A3854 = 0x008A3854u;
inline constexpr unsigned rdata_008A3864 = 0x008A3864u;
inline constexpr unsigned rdata_008A3880 = 0x008A3880u;
inline constexpr unsigned rdata_008A388C = 0x008A388Cu;
inline constexpr unsigned rdata_008A3898 = 0x008A3898u;
inline constexpr unsigned rdata_008A38A8 = 0x008A38A8u;
inline constexpr unsigned rdata_008A38C0 = 0x008A38C0u;
inline constexpr unsigned rdata_008A38D8 = 0x008A38D8u;
inline constexpr unsigned rdata_008A393C = 0x008A393Cu;
inline constexpr unsigned rdata_008A3958 = 0x008A3958u;
inline constexpr unsigned rdata_008A396C = 0x008A396Cu;
inline constexpr unsigned rdata_008A3990 = 0x008A3990u;
inline constexpr unsigned rdata_008A3D30 = 0x008A3D30u;
inline constexpr unsigned rdata_008A3D40 = 0x008A3D40u;
inline constexpr unsigned rdata_008A3D54 = 0x008A3D54u;
inline constexpr unsigned rdata_008A3D6C = 0x008A3D6Cu;
inline constexpr unsigned rdata_008A3D80 = 0x008A3D80u;
inline constexpr unsigned rdata_008A3D98 = 0x008A3D98u;
inline constexpr unsigned rdata_008A569C = 0x008A569Cu;
inline constexpr unsigned rdata_008A56B2 = 0x008A56B2u;
inline constexpr unsigned rdata_008A5AA8 = 0x008A5AA8u;
inline constexpr unsigned rdata_008A5AB8 = 0x008A5AB8u;
inline constexpr unsigned rdata_008A5ACC = 0x008A5ACCu;
inline constexpr unsigned rdata_008A5ADC = 0x008A5ADCu;
inline constexpr unsigned rdata_008A5AF4 = 0x008A5AF4u;
inline constexpr unsigned rdata_008A5B10 = 0x008A5B10u;
inline constexpr unsigned rdata_008A5B2C = 0x008A5B2Cu;
inline constexpr unsigned rdata_008A5B44 = 0x008A5B44u;
inline constexpr unsigned rdata_008A5B5C = 0x008A5B5Cu;
inline constexpr unsigned rdata_008A5B74 = 0x008A5B74u;
inline constexpr unsigned rdata_008A5B8C = 0x008A5B8Cu;
inline constexpr unsigned rdata_008A5BA4 = 0x008A5BA4u;
inline constexpr unsigned rdata_008A5BBC = 0x008A5BBCu;
inline constexpr unsigned rdata_008A5BD4 = 0x008A5BD4u;
inline constexpr unsigned rdata_008A5BEC = 0x008A5BECu;
inline constexpr unsigned rdata_008A5C04 = 0x008A5C04u;
inline constexpr unsigned rdata_008A5C1C = 0x008A5C1Cu;
inline constexpr unsigned rdata_008A5C34 = 0x008A5C34u;
inline constexpr unsigned rdata_008A5C4C = 0x008A5C4Cu;
inline constexpr unsigned rdata_008A5C68 = 0x008A5C68u;
inline constexpr unsigned rdata_008A5C84 = 0x008A5C84u;
inline constexpr unsigned rdata_008A5CA0 = 0x008A5CA0u;
inline constexpr unsigned rdata_008A5CBC = 0x008A5CBCu;
inline constexpr unsigned rdata_008A5CD4 = 0x008A5CD4u;
inline constexpr unsigned rdata_008A5CE8 = 0x008A5CE8u;
inline constexpr unsigned rdata_008A5D00 = 0x008A5D00u;
inline constexpr unsigned rdata_008A5D14 = 0x008A5D14u;
inline constexpr unsigned rdata_008A5D2C = 0x008A5D2Cu;
inline constexpr unsigned rdata_008A5D44 = 0x008A5D44u;
inline constexpr unsigned rdata_008A5D58 = 0x008A5D58u;
inline constexpr unsigned rdata_008A5D6C = 0x008A5D6Cu;
inline constexpr unsigned rdata_008A5D84 = 0x008A5D84u;
inline constexpr unsigned rdata_008A5D9C = 0x008A5D9Cu;
inline constexpr unsigned rdata_008A5DB4 = 0x008A5DB4u;
inline constexpr unsigned rdata_008A5DCC = 0x008A5DCCu;
inline constexpr unsigned rdata_008A5DE0 = 0x008A5DE0u;
inline constexpr unsigned rdata_008A5DF4 = 0x008A5DF4u;
inline constexpr unsigned rdata_008A5E04 = 0x008A5E04u;
inline constexpr unsigned rdata_008A5E18 = 0x008A5E18u;
inline constexpr unsigned rdata_008A5E2C = 0x008A5E2Cu;
inline constexpr unsigned rdata_008A5E3C = 0x008A5E3Cu;
inline constexpr unsigned rdata_008A5E4C = 0x008A5E4Cu;
inline constexpr unsigned rdata_008A5E5C = 0x008A5E5Cu;
inline constexpr unsigned rdata_008A5E70 = 0x008A5E70u;
inline constexpr unsigned rdata_008A5E8C = 0x008A5E8Cu;
inline constexpr unsigned rdata_008A5EA4 = 0x008A5EA4u;
inline constexpr unsigned rdata_008A5EB4 = 0x008A5EB4u;
inline constexpr unsigned rdata_008A5EC4 = 0x008A5EC4u;
inline constexpr unsigned rdata_008A5ED4 = 0x008A5ED4u;
inline constexpr unsigned rdata_008A5EE4 = 0x008A5EE4u;
inline constexpr unsigned rdata_008A5EF4 = 0x008A5EF4u;
inline constexpr unsigned rdata_008A5F04 = 0x008A5F04u;
inline constexpr unsigned rdata_008A5F1C = 0x008A5F1Cu;
inline constexpr unsigned rdata_008A5F30 = 0x008A5F30u;
inline constexpr unsigned rdata_008A5F40 = 0x008A5F40u;
inline constexpr unsigned rdata_008A5F50 = 0x008A5F50u;
inline constexpr unsigned rdata_008A5F68 = 0x008A5F68u;
inline constexpr unsigned rdata_008A5F7C = 0x008A5F7Cu;
inline constexpr unsigned rdata_008A5F9C = 0x008A5F9Cu;
inline constexpr unsigned rdata_008A5FB8 = 0x008A5FB8u;
inline constexpr unsigned rdata_008A5FD4 = 0x008A5FD4u;
inline constexpr unsigned rdata_008A5FEC = 0x008A5FECu;
inline constexpr unsigned rdata_008A6000 = 0x008A6000u;
inline constexpr unsigned rdata_008A601C = 0x008A601Cu;
inline constexpr unsigned rdata_008A6034 = 0x008A6034u;
inline constexpr unsigned rdata_008A6048 = 0x008A6048u;
inline constexpr unsigned rdata_008A6060 = 0x008A6060u;
inline constexpr unsigned rdata_008A6074 = 0x008A6074u;
inline constexpr unsigned rdata_008A6090 = 0x008A6090u;
inline constexpr unsigned rdata_008A60A8 = 0x008A60A8u;
inline constexpr unsigned rdata_008A60C0 = 0x008A60C0u;
inline constexpr unsigned rdata_008A60D8 = 0x008A60D8u;
inline constexpr unsigned rdata_008A60F0 = 0x008A60F0u;
inline constexpr unsigned rdata_008A6108 = 0x008A6108u;
inline constexpr unsigned rdata_008A6120 = 0x008A6120u;
inline constexpr unsigned rdata_008A6134 = 0x008A6134u;
inline constexpr unsigned rdata_008A614C = 0x008A614Cu;
inline constexpr unsigned rdata_008A6168 = 0x008A6168u;
inline constexpr unsigned rdata_008A6184 = 0x008A6184u;
inline constexpr unsigned rdata_008A619C = 0x008A619Cu;
inline constexpr unsigned rdata_008A61B4 = 0x008A61B4u;
inline constexpr unsigned rdata_008A61D0 = 0x008A61D0u;
inline constexpr unsigned rdata_008A61E8 = 0x008A61E8u;
inline constexpr unsigned rdata_008A6200 = 0x008A6200u;
inline constexpr unsigned rdata_008A6218 = 0x008A6218u;
inline constexpr unsigned rdata_008A622C = 0x008A622Cu;
inline constexpr unsigned rdata_008A62D8 = 0x008A62D8u;
inline constexpr unsigned rdata_008A62F0 = 0x008A62F0u;
inline constexpr unsigned rdata_008A6308 = 0x008A6308u;
inline constexpr unsigned rdata_008A6320 = 0x008A6320u;
inline constexpr unsigned rdata_008A6338 = 0x008A6338u;
inline constexpr unsigned rdata_008A6350 = 0x008A6350u;
inline constexpr unsigned rdata_008A6368 = 0x008A6368u;
inline constexpr unsigned rdata_008A6380 = 0x008A6380u;
inline constexpr unsigned rdata_008A6398 = 0x008A6398u;
inline constexpr unsigned rdata_008A63B0 = 0x008A63B0u;
inline constexpr unsigned rdata_008A63CC = 0x008A63CCu;
inline constexpr unsigned rdata_008A63E4 = 0x008A63E4u;
inline constexpr unsigned rdata_008A63FC = 0x008A63FCu;
inline constexpr unsigned rdata_008A6414 = 0x008A6414u;
inline constexpr unsigned rdata_008A642C = 0x008A642Cu;
inline constexpr unsigned rdata_008A6444 = 0x008A6444u;
inline constexpr unsigned rdata_008A6458 = 0x008A6458u;
inline constexpr unsigned rdata_008A6470 = 0x008A6470u;
inline constexpr unsigned rdata_008A6484 = 0x008A6484u;
inline constexpr unsigned rdata_008A6498 = 0x008A6498u;
inline constexpr unsigned rdata_008A64AC = 0x008A64ACu;
inline constexpr unsigned rdata_008A64C4 = 0x008A64C4u;
inline constexpr unsigned rdata_008A64DC = 0x008A64DCu;
inline constexpr unsigned rdata_008A64F4 = 0x008A64F4u;
inline constexpr unsigned rdata_008A6508 = 0x008A6508u;
inline constexpr unsigned rdata_008A651C = 0x008A651Cu;
inline constexpr unsigned rdata_008A6534 = 0x008A6534u;
inline constexpr unsigned rdata_008A654C = 0x008A654Cu;
inline constexpr unsigned rdata_008A6564 = 0x008A6564u;
inline constexpr unsigned rdata_008A657C = 0x008A657Cu;
inline constexpr unsigned rdata_008A658C = 0x008A658Cu;
inline constexpr unsigned rdata_008A659C = 0x008A659Cu;
inline constexpr unsigned rdata_008A65B0 = 0x008A65B0u;
inline constexpr unsigned rdata_008A65C4 = 0x008A65C4u;
inline constexpr unsigned rdata_008A65D4 = 0x008A65D4u;
inline constexpr unsigned rdata_008A65EC = 0x008A65ECu;
inline constexpr unsigned rdata_008A6600 = 0x008A6600u;
inline constexpr unsigned rdata_008A6618 = 0x008A6618u;
inline constexpr unsigned rdata_008A6630 = 0x008A6630u;
inline constexpr unsigned rdata_008A6644 = 0x008A6644u;
inline constexpr unsigned rdata_008A6654 = 0x008A6654u;
inline constexpr unsigned rdata_008A666C = 0x008A666Cu;
inline constexpr unsigned rdata_008A6680 = 0x008A6680u;
inline constexpr unsigned rdata_008A6698 = 0x008A6698u;
inline constexpr unsigned rdata_008A66B0 = 0x008A66B0u;
inline constexpr unsigned rdata_008A6708 = 0x008A6708u;
inline constexpr unsigned rdata_008A684C = 0x008A684Cu;
inline constexpr unsigned rdata_008A6930 = 0x008A6930u;
inline constexpr unsigned rdata_008A69AC = 0x008A69ACu;
inline constexpr unsigned rdata_008A69C8 = 0x008A69C8u;
inline constexpr unsigned rdata_008A6A14 = 0x008A6A14u;
inline constexpr unsigned rdata_008A6A2C = 0x008A6A2Cu;
inline constexpr unsigned rdata_008A6A44 = 0x008A6A44u;
inline constexpr unsigned rdata_008A6A64 = 0x008A6A64u;
inline constexpr unsigned rdata_008A6A94 = 0x008A6A94u;
inline constexpr unsigned rdata_008A6AAC = 0x008A6AACu;
inline constexpr unsigned rdata_008A6AC8 = 0x008A6AC8u;
inline constexpr unsigned rdata_008A6B00 = 0x008A6B00u;
inline constexpr unsigned rdata_008A6B24 = 0x008A6B24u;
inline constexpr unsigned rdata_008A6B38 = 0x008A6B38u;
inline constexpr unsigned rdata_008A6B98 = 0x008A6B98u;
inline constexpr unsigned rdata_008A6BB8 = 0x008A6BB8u;
inline constexpr unsigned rdata_008A6C4C = 0x008A6C4Cu;
inline constexpr unsigned rdata_008A6C5C = 0x008A6C5Cu;
inline constexpr unsigned rdata_008A6C74 = 0x008A6C74u;
inline constexpr unsigned rdata_008A6C90 = 0x008A6C90u;
inline constexpr unsigned rdata_008A6D0C = 0x008A6D0Cu;
inline constexpr unsigned rdata_008A6D78 = 0x008A6D78u;
inline constexpr unsigned rdata_008A6E64 = 0x008A6E64u;
inline constexpr unsigned rdata_008A6EE8 = 0x008A6EE8u;
inline constexpr unsigned rdata_008A6F00 = 0x008A6F00u;
inline constexpr unsigned rdata_008A6FCC = 0x008A6FCCu;
inline constexpr unsigned rdata_008A6FE4 = 0x008A6FE4u;
inline constexpr unsigned rdata_008A70B4 = 0x008A70B4u;
inline constexpr unsigned rdata_008A71D4 = 0x008A71D4u;
inline constexpr unsigned rdata_008A7270 = 0x008A7270u;
inline constexpr unsigned rdata_008A729C = 0x008A729Cu;
inline constexpr unsigned rdata_008A72B4 = 0x008A72B4u;
inline constexpr unsigned rdata_008A7334 = 0x008A7334u;
inline constexpr unsigned rdata_008A7354 = 0x008A7354u;
inline constexpr unsigned rdata_008A73A8 = 0x008A73A8u;
inline constexpr unsigned rdata_008A73D0 = 0x008A73D0u;
inline constexpr unsigned rdata_008A7418 = 0x008A7418u;
inline constexpr unsigned rdata_008A7438 = 0x008A7438u;
inline constexpr unsigned rdata_008A7454 = 0x008A7454u;
inline constexpr unsigned rdata_008A74E8 = 0x008A74E8u;
inline constexpr unsigned rdata_008A7534 = 0x008A7534u;
inline constexpr unsigned rdata_008A763C = 0x008A763Cu;
inline constexpr unsigned rdata_008A7690 = 0x008A7690u;
inline constexpr unsigned rdata_008A76AC = 0x008A76ACu;
inline constexpr unsigned rdata_008A7720 = 0x008A7720u;
inline constexpr unsigned rdata_008A7770 = 0x008A7770u;
inline constexpr unsigned rdata_008A7784 = 0x008A7784u;
inline constexpr unsigned rdata_008A77B0 = 0x008A77B0u;
inline constexpr unsigned rdata_008A77B8 = 0x008A77B8u;
inline constexpr unsigned rdata_008A77D0 = 0x008A77D0u;
inline constexpr unsigned rdata_008A77E8 = 0x008A77E8u;
inline constexpr unsigned rdata_008A7820 = 0x008A7820u;
inline constexpr unsigned rdata_008A7874 = 0x008A7874u;
inline constexpr unsigned rdata_008A7898 = 0x008A7898u;
inline constexpr unsigned rdata_008A78CC = 0x008A78CCu;
inline constexpr unsigned rdata_008A78D4 = 0x008A78D4u;
inline constexpr unsigned rdata_008A78F8 = 0x008A78F8u;
inline constexpr unsigned rdata_008A7908 = 0x008A7908u;
inline constexpr unsigned rdata_008A7938 = 0x008A7938u;
inline constexpr unsigned rdata_008A7974 = 0x008A7974u;
inline constexpr unsigned rdata_008A79F4 = 0x008A79F4u;
inline constexpr unsigned rdata_008A7A1C = 0x008A7A1Cu;
inline constexpr unsigned rdata_008A7E78 = 0x008A7E78u;
inline constexpr unsigned rdata_008A9418 = 0x008A9418u;
inline constexpr unsigned rdata_008A9424 = 0x008A9424u;
inline constexpr unsigned rdata_008A9434 = 0x008A9434u;
inline constexpr unsigned rdata_008A9444 = 0x008A9444u;
inline constexpr unsigned rdata_008A9458 = 0x008A9458u;
inline constexpr unsigned rdata_008A9468 = 0x008A9468u;
inline constexpr unsigned data_008F61C8 = 0x008F61C8u;
inline constexpr unsigned data_008F6450 = 0x008F6450u;
inline constexpr unsigned data_008F66D0 = 0x008F66D0u;
inline constexpr unsigned data_008F6728 = 0x008F6728u;
inline constexpr unsigned data_008F672C = 0x008F672Cu;
inline constexpr unsigned data_008F7DCC = 0x008F7DCCu;
inline constexpr unsigned data_00901ACC = 0x00901ACCu;
inline constexpr unsigned data_00901AD0 = 0x00901AD0u;
inline constexpr unsigned data_00901AEC = 0x00901AECu;
inline constexpr unsigned data_0090D8F8 = 0x0090D8F8u;
inline constexpr unsigned data_0090D8FC = 0x0090D8FCu;
inline constexpr unsigned data_0090D900 = 0x0090D900u;
inline constexpr unsigned data_0090D904 = 0x0090D904u;
inline constexpr unsigned data_0090D908 = 0x0090D908u;
inline constexpr unsigned data_0090D90C = 0x0090D90Cu;
inline constexpr unsigned data_0090D910 = 0x0090D910u;
inline constexpr unsigned data_0090D914 = 0x0090D914u;
inline constexpr unsigned data_0090D918 = 0x0090D918u;
inline constexpr unsigned data_0090D91C = 0x0090D91Cu;
inline constexpr unsigned data_0090D920 = 0x0090D920u;
inline constexpr unsigned data_0090D924 = 0x0090D924u;
inline constexpr unsigned data_0090D928 = 0x0090D928u;
inline constexpr unsigned data_0090D92C = 0x0090D92Cu;
inline constexpr unsigned data_0090D930 = 0x0090D930u;
inline constexpr unsigned data_0090D934 = 0x0090D934u;
inline constexpr unsigned data_0090D938 = 0x0090D938u;
inline constexpr unsigned data_0090D93C = 0x0090D93Cu;
inline constexpr unsigned data_0090D940 = 0x0090D940u;
inline constexpr unsigned data_0090D944 = 0x0090D944u;
inline constexpr unsigned data_0090D948 = 0x0090D948u;
inline constexpr unsigned data_0090D94C = 0x0090D94Cu;
inline constexpr unsigned data_0090D950 = 0x0090D950u;
inline constexpr unsigned data_0090D954 = 0x0090D954u;
inline constexpr unsigned data_0090D958 = 0x0090D958u;
inline constexpr unsigned data_0090D95C = 0x0090D95Cu;
inline constexpr unsigned data_0090D960 = 0x0090D960u;
inline constexpr unsigned data_0090D964 = 0x0090D964u;
inline constexpr unsigned data_0090D968 = 0x0090D968u;
inline constexpr unsigned data_0090D96C = 0x0090D96Cu;
inline constexpr unsigned bss_00911214 = 0x00911214u;
inline constexpr unsigned bss_00911218 = 0x00911218u;
inline constexpr unsigned bss_0091121C = 0x0091121Cu;
inline constexpr unsigned bss_00911220 = 0x00911220u;
inline constexpr unsigned bss_00911224 = 0x00911224u;
inline constexpr unsigned bss_00911228 = 0x00911228u;
inline constexpr unsigned bss_0091122C = 0x0091122Cu;
inline constexpr unsigned bss_00911230 = 0x00911230u;
inline constexpr unsigned bss_00913BEC = 0x00913BECu;
inline constexpr unsigned bss_00913BF0 = 0x00913BF0u;
inline constexpr unsigned bss_00913C1C = 0x00913C1Cu;
inline constexpr unsigned bss_00913C20 = 0x00913C20u;
inline constexpr unsigned bss_00913C24 = 0x00913C24u;
inline constexpr unsigned bss_00913C28 = 0x00913C28u;
inline constexpr unsigned bss_00913C2C = 0x00913C2Cu;
inline constexpr unsigned bss_00913C30 = 0x00913C30u;
inline constexpr unsigned bss_00913C34 = 0x00913C34u;
inline constexpr unsigned bss_00913C38 = 0x00913C38u;
inline constexpr unsigned bss_00914AA0 = 0x00914AA0u;
inline constexpr unsigned bss_00914AA4 = 0x00914AA4u;
inline constexpr unsigned bss_00915FF8 = 0x00915FF8u;
inline constexpr unsigned bss_0091CC4C = 0x0091CC4Cu;
inline constexpr unsigned bss_0091CC50 = 0x0091CC50u;
inline constexpr unsigned bss_0091CC54 = 0x0091CC54u;
inline constexpr unsigned bss_0091CC58 = 0x0091CC58u;
inline constexpr unsigned bss_0091DC70 = 0x0091DC70u;
inline constexpr unsigned bss_0091DC74 = 0x0091DC74u;
inline constexpr unsigned bss_0091DC80 = 0x0091DC80u;
inline constexpr unsigned bss_0091DC84 = 0x0091DC84u;
inline constexpr unsigned bss_0091DC8C = 0x0091DC8Cu;
inline constexpr unsigned bss_0091DC90 = 0x0091DC90u;
inline constexpr unsigned bss_0091DC94 = 0x0091DC94u;
inline constexpr unsigned bss_0091DC98 = 0x0091DC98u;
inline constexpr unsigned bss_0091DC9C = 0x0091DC9Cu;
inline constexpr unsigned bss_0091DCA0 = 0x0091DCA0u;
inline constexpr unsigned bss_0091DD80 = 0x0091DD80u;
inline constexpr unsigned bss_0091DD88 = 0x0091DD88u;
inline constexpr unsigned bss_0091DD89 = 0x0091DD89u;
inline constexpr unsigned bss_0091DD8A = 0x0091DD8Au;
inline constexpr unsigned bss_0091DDC0 = 0x0091DDC0u;
inline constexpr unsigned bss_0091E01C = 0x0091E01Cu;
inline constexpr unsigned bss_0091E020 = 0x0091E020u;
inline constexpr unsigned bss_0091E024 = 0x0091E024u;
inline constexpr unsigned bss_0091E028 = 0x0091E028u;
inline constexpr unsigned bss_0091E02C = 0x0091E02Cu;
inline constexpr unsigned bss_0091E030 = 0x0091E030u;
inline constexpr unsigned bss_0091E038 = 0x0091E038u;
inline constexpr unsigned bss_0091E03C = 0x0091E03Cu;
inline constexpr unsigned bss_0091E040 = 0x0091E040u;
inline constexpr unsigned bss_0091E044 = 0x0091E044u;
inline constexpr unsigned bss_0091E048 = 0x0091E048u;
inline constexpr unsigned bss_0091E04C = 0x0091E04Cu;
inline constexpr unsigned bss_0091E050 = 0x0091E050u;
inline constexpr unsigned bss_0091E054 = 0x0091E054u;
inline constexpr unsigned bss_0091E058 = 0x0091E058u;
inline constexpr unsigned bss_0091E05C = 0x0091E05Cu;
inline constexpr unsigned bss_0091E060 = 0x0091E060u;
inline constexpr unsigned bss_0091E064 = 0x0091E064u;
inline constexpr unsigned bss_0091E07C = 0x0091E07Cu;
inline constexpr unsigned bss_0091E080 = 0x0091E080u;
inline constexpr unsigned bss_0091E084 = 0x0091E084u;
inline constexpr unsigned bss_0091E088 = 0x0091E088u;
inline constexpr unsigned bss_0091E08C = 0x0091E08Cu;
inline constexpr unsigned bss_0091E090 = 0x0091E090u;
inline constexpr unsigned bss_0091E094 = 0x0091E094u;
inline constexpr unsigned bss_0091E098 = 0x0091E098u;
inline constexpr unsigned bss_0091E0E8 = 0x0091E0E8u;
inline constexpr unsigned bss_0091E0EC = 0x0091E0ECu;
inline constexpr unsigned bss_0091E0F0 = 0x0091E0F0u;
inline constexpr unsigned bss_0091E0F4 = 0x0091E0F4u;
inline constexpr unsigned bss_0091E0F8 = 0x0091E0F8u;
inline constexpr unsigned bss_0091E0FC = 0x0091E0FCu;
inline constexpr unsigned bss_0091E100 = 0x0091E100u;
inline constexpr unsigned bss_0091E104 = 0x0091E104u;
inline constexpr unsigned bss_0091E120 = 0x0091E120u;
inline constexpr unsigned bss_0091E124 = 0x0091E124u;
inline constexpr unsigned bss_0091E128 = 0x0091E128u;
inline constexpr unsigned bss_0091E12C = 0x0091E12Cu;
inline constexpr unsigned bss_009203A0 = 0x009203A0u;
inline constexpr unsigned bss_009203C8 = 0x009203C8u;
inline constexpr unsigned bss_009203F8 = 0x009203F8u;
inline constexpr unsigned bss_00920488 = 0x00920488u;
inline constexpr unsigned bss_0092048C = 0x0092048Cu;
inline constexpr unsigned bss_00920490 = 0x00920490u;
inline constexpr unsigned bss_00920494 = 0x00920494u;
inline constexpr unsigned bss_00920498 = 0x00920498u;
inline constexpr unsigned bss_0092049C = 0x0092049Cu;
inline constexpr unsigned bss_009204A8 = 0x009204A8u;
inline constexpr unsigned bss_009204AC = 0x009204ACu;
inline constexpr unsigned bss_009204B0 = 0x009204B0u;
inline constexpr unsigned bss_009204B4 = 0x009204B4u;
inline constexpr unsigned bss_009204BC = 0x009204BCu;
inline constexpr unsigned bss_009204C0 = 0x009204C0u;
inline constexpr unsigned bss_009204C8 = 0x009204C8u;
inline constexpr unsigned bss_009204CC = 0x009204CCu;
inline constexpr unsigned bss_009204D4 = 0x009204D4u;
inline constexpr unsigned bss_009204D8 = 0x009204D8u;
inline constexpr unsigned bss_009204FC = 0x009204FCu;
inline constexpr unsigned bss_00920500 = 0x00920500u;
inline constexpr unsigned bss_00920520 = 0x00920520u;
inline constexpr unsigned bss_00920524 = 0x00920524u;
inline constexpr unsigned bss_00920528 = 0x00920528u;
inline constexpr unsigned bss_0092052C = 0x0092052Cu;
inline constexpr unsigned bss_00920548 = 0x00920548u;
inline constexpr unsigned bss_0092054C = 0x0092054Cu;
inline constexpr unsigned bss_0092056C = 0x0092056Cu;
inline constexpr unsigned bss_00920570 = 0x00920570u;
inline constexpr unsigned bss_00920574 = 0x00920574u;
inline constexpr unsigned bss_00920578 = 0x00920578u;
inline constexpr unsigned bss_0092058C = 0x0092058Cu;
inline constexpr unsigned bss_00920590 = 0x00920590u;
inline constexpr unsigned bss_00920598 = 0x00920598u;
inline constexpr unsigned bss_0092059C = 0x0092059Cu;
inline constexpr unsigned bss_009205A0 = 0x009205A0u;
inline constexpr unsigned bss_009205A4 = 0x009205A4u;
inline constexpr unsigned bss_009205B4 = 0x009205B4u;
inline constexpr unsigned bss_009205B8 = 0x009205B8u;
inline constexpr unsigned bss_009205BC = 0x009205BCu;
inline constexpr unsigned bss_00920DE0 = 0x00920DE0u;
inline constexpr unsigned bss_00920DE4 = 0x00920DE4u;
inline constexpr unsigned bss_00920E28 = 0x00920E28u;
inline constexpr unsigned bss_00920E2C = 0x00920E2Cu;
inline constexpr unsigned bss_00920E30 = 0x00920E30u;
inline constexpr unsigned bss_00920E34 = 0x00920E34u;
inline constexpr unsigned bss_00925984 = 0x00925984u;
inline constexpr unsigned bss_0092C69C = 0x0092C69Cu;
inline constexpr unsigned bss_0092C6A0 = 0x0092C6A0u;
inline constexpr unsigned bss_0092C6A4 = 0x0092C6A4u;
inline constexpr unsigned bss_0092C6A8 = 0x0092C6A8u;
inline constexpr unsigned bss_0092C6AC = 0x0092C6ACu;
inline constexpr unsigned bss_0092C6B0 = 0x0092C6B0u;
inline constexpr unsigned bss_0092C6B4 = 0x0092C6B4u;
inline constexpr unsigned bss_0092C6B8 = 0x0092C6B8u;
inline constexpr unsigned bss_0092C6BC = 0x0092C6BCu;
inline constexpr unsigned bss_0092C6C0 = 0x0092C6C0u;
inline constexpr unsigned bss_0092C6C4 = 0x0092C6C4u;
inline constexpr unsigned bss_0092C6C8 = 0x0092C6C8u;
}  // namespace at


// Individual original Subrelease FuncInfo payloads; one unwind state each.

// 0x008CA8F0: two unwind states, one catch-all, one try block, FuncInfo at +52.
struct __attribute__((packed)) Rdata_008CA8F0 {
    struct __attribute__((packed)) UnwindEntry {
        int32_t next_state;
        NfsCodePtr action;
    } unwind[2];
    uint32_t catch_adjectives;
    NfsPtr catch_type;
    int32_t catch_object_offset;
    NfsCodePtr catch_handler;
    int32_t try_low;
    int32_t try_high;
    int32_t catch_high;
    int32_t catch_count;
    NfsPtr catch_map;
    uint32_t magic;
    int32_t max_state;
    NfsPtr unwind_map;
    uint32_t try_count;
    NfsPtr try_map;
    uint32_t ip_count;
    NfsPtr ip_map;
};
static_assert(sizeof(Rdata_008CA8F0) == 80);
static_assert(offsetof(Rdata_008CA8F0, catch_adjectives) == 16);
static_assert(offsetof(Rdata_008CA8F0, try_low) == 32);
static_assert(offsetof(Rdata_008CA8F0, magic) == 52);
extern NFS_COPY_READONLY Rdata_008CA8F0 NFS_COPY_NAME(rdata_008CA8F0);

// 0x008CA9E0: two unwind states, one catch-all, one try block, FuncInfo at +52.
struct __attribute__((packed)) Rdata_008CA9E0 {
    struct __attribute__((packed)) UnwindEntry {
        int32_t next_state;
        NfsCodePtr action;
    } unwind[2];
    uint32_t catch_adjectives;
    NfsPtr catch_type;
    int32_t catch_object_offset;
    NfsCodePtr catch_handler;
    int32_t try_low;
    int32_t try_high;
    int32_t catch_high;
    int32_t catch_count;
    NfsPtr catch_map;
    uint32_t magic;
    int32_t max_state;
    NfsPtr unwind_map;
    uint32_t try_count;
    NfsPtr try_map;
    uint32_t ip_count;
    NfsPtr ip_map;
};
static_assert(sizeof(Rdata_008CA9E0) == 80);
static_assert(offsetof(Rdata_008CA9E0, catch_adjectives) == 16);
static_assert(offsetof(Rdata_008CA9E0, try_low) == 32);
static_assert(offsetof(Rdata_008CA9E0, magic) == 52);
extern NFS_COPY_READONLY Rdata_008CA9E0 NFS_COPY_NAME(rdata_008CA9E0);

// 0x008CAA30: two unwind states, one catch-all, one try block, FuncInfo at +52.
struct __attribute__((packed)) Rdata_008CAA30 {
    struct __attribute__((packed)) UnwindEntry {
        int32_t next_state;
        NfsCodePtr action;
    } unwind[2];
    uint32_t catch_adjectives;
    NfsPtr catch_type;
    int32_t catch_object_offset;
    NfsCodePtr catch_handler;
    int32_t try_low;
    int32_t try_high;
    int32_t catch_high;
    int32_t catch_count;
    NfsPtr catch_map;
    uint32_t magic;
    int32_t max_state;
    NfsPtr unwind_map;
    uint32_t try_count;
    NfsPtr try_map;
    uint32_t ip_count;
    NfsPtr ip_map;
};
static_assert(sizeof(Rdata_008CAA30) == 80);
static_assert(offsetof(Rdata_008CAA30, catch_adjectives) == 16);
static_assert(offsetof(Rdata_008CAA30, try_low) == 32);
static_assert(offsetof(Rdata_008CAA30, magic) == 52);
extern NFS_COPY_READONLY Rdata_008CAA30 NFS_COPY_NAME(rdata_008CAA30);

// 0x008CAB20: two unwind states, one catch-all, one try block, FuncInfo at +52.
struct __attribute__((packed)) Rdata_008CAB20 {
    struct __attribute__((packed)) UnwindEntry {
        int32_t next_state;
        NfsCodePtr action;
    } unwind[2];
    uint32_t catch_adjectives;
    NfsPtr catch_type;
    int32_t catch_object_offset;
    NfsCodePtr catch_handler;
    int32_t try_low;
    int32_t try_high;
    int32_t catch_high;
    int32_t catch_count;
    NfsPtr catch_map;
    uint32_t magic;
    int32_t max_state;
    NfsPtr unwind_map;
    uint32_t try_count;
    NfsPtr try_map;
    uint32_t ip_count;
    NfsPtr ip_map;
};
static_assert(sizeof(Rdata_008CAB20) == 80);
static_assert(offsetof(Rdata_008CAB20, catch_adjectives) == 16);
static_assert(offsetof(Rdata_008CAB20, try_low) == 32);
static_assert(offsetof(Rdata_008CAB20, magic) == 52);
extern NFS_COPY_READONLY Rdata_008CAB20 NFS_COPY_NAME(rdata_008CAB20);

// 0x008D5E58: two unwind states, one catch-all, one try block, FuncInfo at +52.
struct __attribute__((packed)) Rdata_008D5E58 {
    struct __attribute__((packed)) UnwindEntry {
        int32_t next_state;
        NfsCodePtr action;
    } unwind[2];
    uint32_t catch_adjectives;
    NfsPtr catch_type;
    int32_t catch_object_offset;
    NfsCodePtr catch_handler;
    int32_t try_low;
    int32_t try_high;
    int32_t catch_high;
    int32_t catch_count;
    NfsPtr catch_map;
    uint32_t magic;
    int32_t max_state;
    NfsPtr unwind_map;
    uint32_t try_count;
    NfsPtr try_map;
    uint32_t ip_count;
    NfsPtr ip_map;
};
static_assert(sizeof(Rdata_008D5E58) == 80);
static_assert(offsetof(Rdata_008D5E58, catch_adjectives) == 16);
static_assert(offsetof(Rdata_008D5E58, try_low) == 32);
static_assert(offsetof(Rdata_008D5E58, magic) == 52);
extern NFS_COPY_READONLY Rdata_008D5E58 NFS_COPY_NAME(rdata_008D5E58);

// 0x008D6E94: two unwind states, one catch-all, one try block, FuncInfo at +52.
struct __attribute__((packed)) Rdata_008D6E94 {
    struct __attribute__((packed)) UnwindEntry {
        int32_t next_state;
        NfsCodePtr action;
    } unwind[2];
    uint32_t catch_adjectives;
    NfsPtr catch_type;
    int32_t catch_object_offset;
    NfsCodePtr catch_handler;
    int32_t try_low;
    int32_t try_high;
    int32_t catch_high;
    int32_t catch_count;
    NfsPtr catch_map;
    uint32_t magic;
    int32_t max_state;
    NfsPtr unwind_map;
    uint32_t try_count;
    NfsPtr try_map;
    uint32_t ip_count;
    NfsPtr ip_map;
};
static_assert(sizeof(Rdata_008D6E94) == 80);
static_assert(offsetof(Rdata_008D6E94, catch_adjectives) == 16);
static_assert(offsetof(Rdata_008D6E94, try_low) == 32);
static_assert(offsetof(Rdata_008D6E94, magic) == 52);
extern NFS_COPY_READONLY Rdata_008D6E94 NFS_COPY_NAME(rdata_008D6E94);

// 0x008D6EE4: two unwind states, one catch-all, one try block, FuncInfo at +52.
struct __attribute__((packed)) Rdata_008D6EE4 {
    struct __attribute__((packed)) UnwindEntry {
        int32_t next_state;
        NfsCodePtr action;
    } unwind[2];
    uint32_t catch_adjectives;
    NfsPtr catch_type;
    int32_t catch_object_offset;
    NfsCodePtr catch_handler;
    int32_t try_low;
    int32_t try_high;
    int32_t catch_high;
    int32_t catch_count;
    NfsPtr catch_map;
    uint32_t magic;
    int32_t max_state;
    NfsPtr unwind_map;
    uint32_t try_count;
    NfsPtr try_map;
    uint32_t ip_count;
    NfsPtr ip_map;
};
static_assert(sizeof(Rdata_008D6EE4) == 80);
static_assert(offsetof(Rdata_008D6EE4, catch_adjectives) == 16);
static_assert(offsetof(Rdata_008D6EE4, try_low) == 32);
static_assert(offsetof(Rdata_008D6EE4, magic) == 52);
extern NFS_COPY_READONLY Rdata_008D6EE4 NFS_COPY_NAME(rdata_008D6EE4);

// 0x008D6F34: two unwind states, one catch-all, one try block, FuncInfo at +52.
struct __attribute__((packed)) Rdata_008D6F34 {
    struct __attribute__((packed)) UnwindEntry {
        int32_t next_state;
        NfsCodePtr action;
    } unwind[2];
    uint32_t catch_adjectives;
    NfsPtr catch_type;
    int32_t catch_object_offset;
    NfsCodePtr catch_handler;
    int32_t try_low;
    int32_t try_high;
    int32_t catch_high;
    int32_t catch_count;
    NfsPtr catch_map;
    uint32_t magic;
    int32_t max_state;
    NfsPtr unwind_map;
    uint32_t try_count;
    NfsPtr try_map;
    uint32_t ip_count;
    NfsPtr ip_map;
};
static_assert(sizeof(Rdata_008D6F34) == 80);
static_assert(offsetof(Rdata_008D6F34, catch_adjectives) == 16);
static_assert(offsetof(Rdata_008D6F34, try_low) == 32);
static_assert(offsetof(Rdata_008D6F34, magic) == 52);
extern NFS_COPY_READONLY Rdata_008D6F34 NFS_COPY_NAME(rdata_008D6F34);

// 0x008E1AD8: two unwind states, one catch-all, one try block, FuncInfo at +52.
struct __attribute__((packed)) Rdata_008E1AD8 {
    struct __attribute__((packed)) UnwindEntry {
        int32_t next_state;
        NfsCodePtr action;
    } unwind[2];
    uint32_t catch_adjectives;
    NfsPtr catch_type;
    int32_t catch_object_offset;
    NfsCodePtr catch_handler;
    int32_t try_low;
    int32_t try_high;
    int32_t catch_high;
    int32_t catch_count;
    NfsPtr catch_map;
    uint32_t magic;
    int32_t max_state;
    NfsPtr unwind_map;
    uint32_t try_count;
    NfsPtr try_map;
    uint32_t ip_count;
    NfsPtr ip_map;
};
static_assert(sizeof(Rdata_008E1AD8) == 80);
static_assert(offsetof(Rdata_008E1AD8, catch_adjectives) == 16);
static_assert(offsetof(Rdata_008E1AD8, try_low) == 32);
static_assert(offsetof(Rdata_008E1AD8, magic) == 52);
extern NFS_COPY_READONLY Rdata_008E1AD8 NFS_COPY_NAME(rdata_008E1AD8);

// 0x008E29EC: two unwind states, one catch-all, one try block, FuncInfo at +52.
struct __attribute__((packed)) Rdata_008E29EC {
    struct __attribute__((packed)) UnwindEntry {
        int32_t next_state;
        NfsCodePtr action;
    } unwind[2];
    uint32_t catch_adjectives;
    NfsPtr catch_type;
    int32_t catch_object_offset;
    NfsCodePtr catch_handler;
    int32_t try_low;
    int32_t try_high;
    int32_t catch_high;
    int32_t catch_count;
    NfsPtr catch_map;
    uint32_t magic;
    int32_t max_state;
    NfsPtr unwind_map;
    uint32_t try_count;
    NfsPtr try_map;
    uint32_t ip_count;
    NfsPtr ip_map;
};
static_assert(sizeof(Rdata_008E29EC) == 80);
static_assert(offsetof(Rdata_008E29EC, catch_adjectives) == 16);
static_assert(offsetof(Rdata_008E29EC, try_low) == 32);
static_assert(offsetof(Rdata_008E29EC, magic) == 52);
extern NFS_COPY_READONLY Rdata_008E29EC NFS_COPY_NAME(rdata_008E29EC);

// Original one-state static-hash guard unwind maps and FuncInfo records.
struct __attribute__((packed)) NativeGuardUnwindInfo {
    int32_t next_state;
    NfsCodePtr action;
    uint32_t magic;
    int32_t max_state;
    NfsPtr unwind_map;
    uint32_t try_count;
    NfsPtr try_map;
    uint32_t ip_count;
    NfsPtr ip_map;
};
static_assert(sizeof(NativeGuardUnwindInfo) == 36);
static_assert(offsetof(NativeGuardUnwindInfo, magic) == 8);
static_assert(offsetof(NativeGuardUnwindInfo, unwind_map) == 16);
extern NFS_COPY_READONLY NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008CC030);
extern NFS_COPY_READONLY uint8_t rdata_008CC038[28] __asm__("rdata_008CC038");
extern NFS_COPY_READONLY NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008CC054);
extern NFS_COPY_READONLY uint8_t rdata_008CC05C[28] __asm__("rdata_008CC05C");
extern NFS_COPY_READONLY NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008CC078);
extern NFS_COPY_READONLY uint8_t rdata_008CC080[28] __asm__("rdata_008CC080");
extern NFS_COPY_READONLY NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008CC09C);
extern NFS_COPY_READONLY uint8_t rdata_008CC0A4[28] __asm__("rdata_008CC0A4");
extern NFS_COPY_READONLY NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008CD044);
extern NFS_COPY_READONLY uint8_t rdata_008CD04C[28] __asm__("rdata_008CD04C");
extern NFS_COPY_READONLY NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008CD1F8);
extern NFS_COPY_READONLY uint8_t rdata_008CD200[28] __asm__("rdata_008CD200");
extern NFS_COPY_READONLY NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008CD370);
extern NFS_COPY_READONLY uint8_t rdata_008CD378[28] __asm__("rdata_008CD378");
extern NFS_COPY_READONLY NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008CD394);
extern NFS_COPY_READONLY uint8_t rdata_008CD39C[28] __asm__("rdata_008CD39C");
extern NFS_COPY_READONLY NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008CD4B8);
extern NFS_COPY_READONLY uint8_t rdata_008CD4C0[28] __asm__("rdata_008CD4C0");
extern NFS_COPY_READONLY NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008CE9C8);
extern NFS_COPY_READONLY uint8_t rdata_008CE9D0[28] __asm__("rdata_008CE9D0");
extern NFS_COPY_READONLY NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008D0644);
extern NFS_COPY_READONLY uint8_t rdata_008D064C[28] __asm__("rdata_008D064C");
extern NFS_COPY_READONLY NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008D06B0);
extern NFS_COPY_READONLY uint8_t rdata_008D06B8[28] __asm__("rdata_008D06B8");
extern NFS_COPY_READONLY NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008D33DC);
extern NFS_COPY_READONLY uint8_t rdata_008D33E4[28] __asm__("rdata_008D33E4");
extern NFS_COPY_READONLY NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008D342C);
extern NFS_COPY_READONLY uint8_t rdata_008D3434[28] __asm__("rdata_008D3434");
extern NFS_COPY_READONLY NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008D3450);
extern NFS_COPY_READONLY uint8_t rdata_008D3458[28] __asm__("rdata_008D3458");
extern NFS_COPY_READONLY NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008D3474);
extern NFS_COPY_READONLY uint8_t rdata_008D347C[28] __asm__("rdata_008D347C");
extern NFS_COPY_READONLY NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008D3498);
extern NFS_COPY_READONLY uint8_t rdata_008D34A0[28] __asm__("rdata_008D34A0");
extern NFS_COPY_READONLY NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008D7240);
extern NFS_COPY_READONLY uint8_t rdata_008D7248[28] __asm__("rdata_008D7248");
extern NFS_COPY_READONLY NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008D7264);
extern NFS_COPY_READONLY uint8_t rdata_008D726C[28] __asm__("rdata_008D726C");
extern NFS_COPY_READONLY NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008D7288);
extern NFS_COPY_READONLY uint8_t rdata_008D7290[28] __asm__("rdata_008D7290");
extern NFS_COPY_READONLY NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008D72AC);
extern NFS_COPY_READONLY uint8_t rdata_008D72B4[28] __asm__("rdata_008D72B4");
extern NFS_COPY_READONLY NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008D72D0);
extern NFS_COPY_READONLY uint8_t rdata_008D72D8[28] __asm__("rdata_008D72D8");
extern NFS_COPY_READONLY NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008D72F4);
extern NFS_COPY_READONLY uint8_t rdata_008D72FC[28] __asm__("rdata_008D72FC");
extern NFS_COPY_READONLY NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008D7318);
extern NFS_COPY_READONLY uint8_t rdata_008D7320[28] __asm__("rdata_008D7320");
extern NFS_COPY_READONLY NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008D733C);
extern NFS_COPY_READONLY uint8_t rdata_008D7344[28] __asm__("rdata_008D7344");
extern NFS_COPY_READONLY NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008D7360);
extern NFS_COPY_READONLY uint8_t rdata_008D7368[28] __asm__("rdata_008D7368");
extern NFS_COPY_READONLY NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008D7384);
extern NFS_COPY_READONLY uint8_t rdata_008D738C[28] __asm__("rdata_008D738C");
extern NFS_COPY_READONLY NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008D73A8);
extern NFS_COPY_READONLY uint8_t rdata_008D73B0[28] __asm__("rdata_008D73B0");
extern NFS_COPY_READONLY NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008D73F0);
extern NFS_COPY_READONLY uint8_t rdata_008D73F8[28] __asm__("rdata_008D73F8");
extern NFS_COPY_READONLY NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008D7414);
extern NFS_COPY_READONLY uint8_t rdata_008D741C[28] __asm__("rdata_008D741C");
extern NFS_COPY_READONLY NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008D8EC4);
extern NFS_COPY_READONLY uint8_t rdata_008D8ECC[28] __asm__("rdata_008D8ECC");
extern NFS_COPY_READONLY NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008D8EE8);
extern NFS_COPY_READONLY uint8_t rdata_008D8EF0[28] __asm__("rdata_008D8EF0");
extern NFS_COPY_READONLY NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008D8F0C);
extern NFS_COPY_READONLY uint8_t rdata_008D8F14[28] __asm__("rdata_008D8F14");
extern NFS_COPY_READONLY NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008D8F30);
extern NFS_COPY_READONLY uint8_t rdata_008D8F38[28] __asm__("rdata_008D8F38");
extern NFS_COPY_READONLY NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008D8F54);
extern NFS_COPY_READONLY uint8_t rdata_008D8F5C[28] __asm__("rdata_008D8F5C");
extern NFS_COPY_READONLY NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008D8F78);
extern NFS_COPY_READONLY uint8_t rdata_008D8F80[28] __asm__("rdata_008D8F80");
extern NFS_COPY_READONLY NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008D99D8);
extern NFS_COPY_READONLY uint8_t rdata_008D99E0[28] __asm__("rdata_008D99E0");
extern NFS_COPY_READONLY NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008D9BD8);
extern NFS_COPY_READONLY uint8_t rdata_008D9BE0[28] __asm__("rdata_008D9BE0");
extern NFS_COPY_READONLY NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008D9BFC);
extern NFS_COPY_READONLY uint8_t rdata_008D9C04[28] __asm__("rdata_008D9C04");
extern NFS_COPY_READONLY NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008DA14C);
extern NFS_COPY_READONLY uint8_t rdata_008DA154[28] __asm__("rdata_008DA154");
extern NFS_COPY_READONLY NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008DA26C);
extern NFS_COPY_READONLY uint8_t rdata_008DA274[28] __asm__("rdata_008DA274");
extern NFS_COPY_READONLY NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008DA38C);
extern NFS_COPY_READONLY uint8_t rdata_008DA394[28] __asm__("rdata_008DA394");
extern NFS_COPY_READONLY NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008DA4AC);
extern NFS_COPY_READONLY uint8_t rdata_008DA4B4[28] __asm__("rdata_008DA4B4");
extern NFS_COPY_READONLY NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008DA4D0);
extern NFS_COPY_READONLY uint8_t rdata_008DA4D8[28] __asm__("rdata_008DA4D8");
extern NFS_COPY_READONLY NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008DA4F4);
extern NFS_COPY_READONLY uint8_t rdata_008DA4FC[28] __asm__("rdata_008DA4FC");
extern NFS_COPY_READONLY NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008DA518);
extern NFS_COPY_READONLY uint8_t rdata_008DA520[28] __asm__("rdata_008DA520");
extern NFS_COPY_READONLY NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008DA53C);
extern NFS_COPY_READONLY uint8_t rdata_008DA544[28] __asm__("rdata_008DA544");
extern NFS_COPY_READONLY NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008DA560);
extern NFS_COPY_READONLY uint8_t rdata_008DA568[28] __asm__("rdata_008DA568");
extern NFS_COPY_READONLY NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008DA584);
extern NFS_COPY_READONLY uint8_t rdata_008DA58C[28] __asm__("rdata_008DA58C");
extern NFS_COPY_READONLY NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008DA5A8);
extern NFS_COPY_READONLY uint8_t rdata_008DA5B0[28] __asm__("rdata_008DA5B0");
extern NFS_COPY_READONLY NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008DA5CC);
extern NFS_COPY_READONLY uint8_t rdata_008DA5D4[28] __asm__("rdata_008DA5D4");
extern NFS_COPY_READONLY NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008DA5F0);
extern NFS_COPY_READONLY uint8_t rdata_008DA5F8[28] __asm__("rdata_008DA5F8");
extern NFS_COPY_READONLY NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008DA614);
extern NFS_COPY_READONLY uint8_t rdata_008DA61C[28] __asm__("rdata_008DA61C");
extern NFS_COPY_READONLY NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008C8928);
extern NFS_COPY_READONLY uint8_t rdata_008C8930[28] __asm__("rdata_008C8930");
extern NFS_COPY_READONLY NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008C8970);
extern NFS_COPY_READONLY uint8_t rdata_008C8978[28] __asm__("rdata_008C8978");
extern NFS_COPY_READONLY NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008C8994);
extern NFS_COPY_READONLY uint8_t rdata_008C899C[28] __asm__("rdata_008C899C");
extern NFS_COPY_READONLY NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008C89B8);
extern NFS_COPY_READONLY uint8_t rdata_008C89C0[28] __asm__("rdata_008C89C0");
extern NFS_COPY_READONLY NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008C89DC);
extern NFS_COPY_READONLY uint8_t rdata_008C89E4[28] __asm__("rdata_008C89E4");
extern NFS_COPY_READONLY NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008C8A00);
extern NFS_COPY_READONLY uint8_t rdata_008C8A08[28] __asm__("rdata_008C8A08");
extern NFS_COPY_READONLY NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008C8A24);
extern NFS_COPY_READONLY uint8_t rdata_008C8A2C[28] __asm__("rdata_008C8A2C");
extern NFS_COPY_READONLY NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008C8A48);
extern NFS_COPY_READONLY uint8_t rdata_008C8A50[28] __asm__("rdata_008C8A50");
extern NFS_COPY_READONLY NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008C8A6C);
extern NFS_COPY_READONLY uint8_t rdata_008C8A74[28] __asm__("rdata_008C8A74");
extern NFS_COPY_READONLY NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008C8A90);
extern NFS_COPY_READONLY uint8_t rdata_008C8A98[28] __asm__("rdata_008C8A98");
extern NFS_COPY_READONLY NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008C8AB4);
extern NFS_COPY_READONLY uint8_t rdata_008C8ABC[28] __asm__("rdata_008C8ABC");
extern NFS_COPY_READONLY NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008C8AD8);
extern NFS_COPY_READONLY uint8_t rdata_008C8AE0[28] __asm__("rdata_008C8AE0");
extern NFS_COPY_READONLY NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008C8B8C);
extern NFS_COPY_READONLY uint8_t rdata_008C8B94[28] __asm__("rdata_008C8B94");
extern NFS_COPY_READONLY NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008C8D18);
extern NFS_COPY_READONLY uint8_t rdata_008C8D20[28] __asm__("rdata_008C8D20");
extern NFS_COPY_READONLY NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008C8DEC);
extern NFS_COPY_READONLY uint8_t rdata_008C8DF4[28] __asm__("rdata_008C8DF4");
extern NFS_COPY_READONLY NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008DD904);
extern NFS_COPY_READONLY uint8_t rdata_008DD90C[28] __asm__("rdata_008DD90C");
extern NFS_COPY_READONLY NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008DD94C);
extern NFS_COPY_READONLY uint8_t rdata_008DD954[28] __asm__("rdata_008DD954");
extern NFS_COPY_READONLY NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008DD928);
extern NFS_COPY_READONLY uint8_t rdata_008DD930[28] __asm__("rdata_008DD930");
extern NFS_COPY_READONLY NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008DD970);
extern NFS_COPY_READONLY uint8_t rdata_008DD978[28] __asm__("rdata_008DD978");
extern NFS_COPY_READONLY NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008DD994);
extern NFS_COPY_READONLY uint8_t rdata_008DD99C[28] __asm__("rdata_008DD99C");
extern NFS_COPY_READONLY NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008DD9B8);
extern NFS_COPY_READONLY uint8_t rdata_008DD9C0[28] __asm__("rdata_008DD9C0");

}  // namespace nfs::copy
