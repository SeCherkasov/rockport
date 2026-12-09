// The objects of the copy of the original's data owned by `attrib`, by
// name: one `extern` declaration per label, of the type its definition has
// in bss.cpp, data.cpp, rdata.cpp, in `nfs::copy`. Code names an object
// here instead of its address in the original: `::nfs::copy::data_008EB1A8`
// for the whole object read with its own type, `NFS_AT(data_008EB290, 0x14)`
// for its address plus an offset (core/original.h). The definitions include
// this header, so a declaration that drifts from its definition does not
// compile. Written by scratchpad/item3/gen_copy.py.
#pragma once

#include "core/original_data/copy.h"
#include "game/attrib/render/fog_colour_storage.h"

namespace nfs::copy {
struct __attribute__((packed)) Bss_00913C48 {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_0091C1A1 {
    uint8_t unk_00;
    uint8_t unk_01[6];
};
struct __attribute__((packed)) Group_0091C1A0 {
    uint8_t bss_0091C1A0;
    Bss_0091C1A1 bss_0091C1A1;
};
struct __attribute__((packed)) Bss_0091DCB0 {
    uint8_t unk_00;
    uint8_t unk_01[3];
};
struct __attribute__((packed)) Bss_009258B0 {
    uint8_t unk_00;
    uint8_t unk_01[3];
};
struct __attribute__((packed)) Bss_009259C0 {
    uint32_t unk_00;
    NfsPtr field_04;
    uint32_t field_08;
    uint8_t unk_0C[4];
};
struct __attribute__((packed)) Bss_00925AEC {
    uint32_t unk_00;
    NfsPtr field_04;
    uint32_t field_08;
};
struct __attribute__((packed)) Bss_00926184 {
    uint8_t unk_00;
    uint8_t unk_01[3];
};
struct __attribute__((packed)) Bss_0092C758 {
    uint32_t unk_00;
    uint8_t unk_04[276];
    uint32_t unk_118;
    uint32_t unk_11C;
    uint32_t unk_120;
    uint32_t unk_124;
    uint32_t unk_128;
    uint32_t unk_12C;
    uint32_t unk_130;
    uint32_t unk_134;
    uint8_t unk_138[84];
    uint32_t unk_18C;
    uint32_t unk_190;
    uint8_t unk_194;
    uint8_t unk_195[3];
};
struct __attribute__((packed)) Bss_0092C8F0 {
    uint32_t field_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_00982A90 {
    uint8_t unk_00;
    uint8_t unk_01[47];
};
struct __attribute__((packed)) Bss_009877C0 {
    uint32_t unk_00;
    NfsPtr field_04;
    uint32_t field_08;
};
static_assert(offsetof(Bss_009877C0, field_04) == 4);
static_assert(offsetof(Bss_009877C0, field_08) == 8);
static_assert(sizeof(Bss_009877C0) == 0xC);
struct __attribute__((packed)) Bss_00988E0C {
    NfsPtr field_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Data_008EB200 {
    float field_00;
    uint32_t unk_04[2];
};
struct __attribute__((packed)) Data_008EB22C {
    uint32_t unk_00[4];
    uint8_t unk_10[3];
};
struct __attribute__((packed)) Data_008EB23F {
    char field_00[6];
    uint8_t unk_06[3];
    uint32_t unk_09[17];
};
struct __attribute__((packed)) Group_008EB22C {
    Data_008EB22C data_008EB22C;
    Data_008EB23F data_008EB23F;
};
static_assert(sizeof(Data_008EB200) == 0x0c);
static_assert(offsetof(Group_008EB22C, data_008EB23F) == 0x13);
static_assert(sizeof(Group_008EB22C) == 0x60);
struct __attribute__((packed)) Data_008EEB20 {
    uint8_t unk_00;
    uint8_t unk_01[3];
};
using Data_008F2930 = uint32_t[62];
struct __attribute__((packed)) Data_008F5C50 {
    uint32_t unk_00;
    uint32_t unk_04[7];
};
struct __attribute__((packed)) Data_008F5C70 {
    uint32_t unk_00;
    uint32_t unk_04;
};
struct __attribute__((packed)) Data_008F5C78 {
    uint32_t unk_00;
    uint32_t unk_04[6];
};
struct __attribute__((packed)) Data_008F5C94 {
    uint32_t unk_00;
    uint32_t unk_04[7];
};
struct __attribute__((packed)) Data_008F5CB4 {
    uint32_t unk_00;
    uint32_t unk_04[7];
};
using Data_008F5D4C = NfsPtr[9];
using Data_008F66E4 = uint32_t[8];
struct __attribute__((packed)) Data_008F6704 {
    NfsPtr field_00[7];
    uint32_t unk_1C[2];
};
struct __attribute__((packed)) Data_008FAE38 {
    uint8_t unk_00;
    uint8_t unk_01[3];
    uint32_t unk_04;
};
struct __attribute__((packed)) Data_009018FC {
    float field_00;
    float field_04;
    uint32_t unk_08;
};
struct __attribute__((packed)) Data_0090190C {
    float field_00;
    float field_04;
    float field_08;
};
struct __attribute__((packed)) Data_00901934 {
    uint8_t unk_00;
    uint8_t unk_01[3];
};
struct __attribute__((packed)) Data_00905CE8 {
    float field_00;
    uint32_t unk_04[2];
};
struct __attribute__((packed)) Data_0090DCB8 {
    uint8_t unk_00;
    uint8_t unk_01[3];
};
struct __attribute__((packed)) Data_0090DCF8 {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Rdata_008928F8 {
    char field_00[17];
    uint8_t unk_11[3];
};
using Rdata_00892920 = char[28];
using Rdata_00892B50 = char[20];
struct __attribute__((packed)) Rdata_00892F00 {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_00892F0C {
    NfsCodePtr field_00[5];
    uint32_t unk_14[5];
};
using Rdata_00892F34 = NfsCodePtr[20];
struct __attribute__((packed)) Rdata_00892F84 {
    char field_00[10];
    uint8_t unk_0A[2];
};
using Rdata_00892F90 = NfsCodePtr[5];
struct __attribute__((packed)) Rdata_00893C70 {
    char field_00[22];
    uint8_t unk_16[2];
};
struct __attribute__((packed)) Rdata_00893C88 {
    char field_00[13];
    uint8_t unk_0D[3];
};
using Rdata_00893C98 = char[8];
struct __attribute__((packed)) Rdata_00893CA0 {
    char field_00[23];
    uint8_t unk_17[1];
};
struct __attribute__((packed)) Rdata_00893CB8 {
    char field_00[17];
    uint8_t field_11;
    uint8_t field_12;
    uint8_t field_13;
};
struct __attribute__((packed)) Rdata_00893CEC {
    char field_00[25];
    uint8_t field_19;
    uint8_t field_1A;
    uint8_t field_1B;
};
struct __attribute__((packed)) Rdata_00893D08 {
    char field_00[22];
    uint8_t field_16;
    uint8_t field_17;
};
struct __attribute__((packed)) Rdata_00893D20 {
    char field_00[27];
    uint8_t field_1B;
    uint8_t field_1C;
    uint8_t field_1D;
    uint8_t field_1E;
    uint8_t field_1F;
    uint8_t field_20;
    uint8_t field_21;
    uint8_t field_22;
    uint8_t field_23;
    uint8_t field_24;
    uint8_t field_25;
    uint8_t field_26;
    uint8_t field_27;
    uint8_t field_28;
    uint8_t field_29;
    uint8_t field_2A;
    uint8_t field_2B;
    uint8_t field_2C;
    uint8_t field_2D;
    uint8_t field_2E;
    uint8_t field_2F;
    uint8_t field_30;
    uint8_t field_31;
    uint8_t field_32;
    uint8_t field_33;
    uint8_t field_34;
    uint8_t field_35;
    uint8_t field_36;
    uint8_t field_37;
};
struct __attribute__((packed)) Rdata_0089D414 {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_0089D428 {
    char field_00[25];
    uint8_t field_19;
    uint8_t field_1A;
    uint8_t field_1B;
};
struct __attribute__((packed)) Rdata_008A0EB0 {
    char field_00[18];
    uint8_t unk_12[2];
};
struct __attribute__((packed)) Rdata_008A3320 {
    char field_00[10];
    uint8_t unk_0A[2];
    NfsCodePtr field_0C[3];
};
struct __attribute__((packed)) Rdata_008A3338 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008A34E8 {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_008A34F8 {
    char field_00[21];
    uint8_t unk_15[3];
};
using Rdata_008A3510 = char[20];
struct __attribute__((packed)) Rdata_008A354C {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_008A3704 {
    uint32_t unk_00;
    uint32_t unk_04[6];
};
struct __attribute__((packed)) Rdata_008A37C8 {
    float field_00;
    uint32_t unk_04[3];
};
using Rdata_008A37D8 = float[3];
struct __attribute__((packed)) Rdata_008A3A04 {
    char field_00[15];
    uint8_t unk_0F[1];
};
using Rdata_008A3A14 = char[16];
using Rdata_008A3A24 = NfsCodePtr[6];
struct __attribute__((packed)) Rdata_008A3A50 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008A3A58 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008A3A98 {
    char field_00[27];
    uint8_t unk_1B[1];
};
using Rdata_008A3AB4 = NfsCodePtr[4];
struct __attribute__((packed)) Rdata_008A3AF0 {
    char field_00[5];
    uint8_t unk_05[3];
};
using Rdata_008A3BA4 = char[16];
using Rdata_008A3BF4 = char[12];
using Rdata_008A42EC = char[8];
struct __attribute__((packed)) Rdata_008A47F0 {
    char field_00[6];
    uint8_t unk_06[2];
};
using Rdata_008A8FAC = char[20];
struct __attribute__((packed)) Rdata_008A8FC0 {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_008A8FCC {
    char field_00[21];
    uint8_t unk_15[3];
};
using Rdata_008A8FE4 = char[16];
struct __attribute__((packed)) Rdata_008A8FF4 {
    char field_00[13];
    uint8_t field_0D;
    uint8_t field_0E;
    uint8_t field_0F;
};
struct __attribute__((packed)) Rdata_008A9004 {
    char field_00[13];
    uint8_t field_0D;
    uint8_t field_0E;
    uint8_t field_0F;
};
struct __attribute__((packed)) Rdata_008A9A54 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_008A9A64 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_008AA9F0 {
    char field_00[17];
    uint8_t unk_11[3];
};
using Rdata_008AAA04 = char[12];
struct __attribute__((packed)) Rdata_008AAE90 {
    float field_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Rdata_008B4924 {
    float field_00;
    char field_04[18];
    uint8_t unk_16[2];
};
struct __attribute__((packed)) Rdata_008B5B04 {
    float field_00;
    uint32_t unk_04;
    uint8_t unk_08[8];
    uint32_t unk_10;
};
using Rdata_008B7444 = char[8];
using Rdata_008B744C = char[8];
struct __attribute__((packed)) Rdata_008B7454 {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_008B7460 {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_008B7470 {
    char field_00[11];
    uint8_t unk_0B[1];
};
using Rdata_008B747C = char[8];
using Rdata_008B7484 = char[8];
struct __attribute__((packed)) Rdata_008B748C {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_008B7494 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_008B74A0 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_008B74B0 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Group_008C8744 {
    uint8_t removed_00[4];  // с 0x008C8744: снято 484 байт (removed.txt)
};
struct __attribute__((packed)) Group_008C8E10 {
    uint8_t removed_00[8];  // с 0x008C8E10: снято 536 байт (removed.txt)
};
struct __attribute__((packed)) Group_008CD4DC {
    uint8_t removed_00[12];  // с 0x008CD4DC: снято 5356 байт (removed.txt)
};
struct __attribute__((packed)) Group_008CE9EC {
    uint8_t removed_00[8];  // с 0x008CE9EC: снято 7256 байт (removed.txt)
};
struct __attribute__((packed)) Group_008D0668 {
    uint8_t removed_00[8];  // с 0x008D0668: снято 72 байт (removed.txt)
};
struct __attribute__((packed)) Group_008DA638 {
    uint8_t removed_00[12];  // с 0x008DA638: снято 13004 байт (removed.txt)
};
struct __attribute__((packed)) Group_008DF544 {
    uint8_t removed_00[4];  // с 0x008DF544: снято 36 байт (removed.txt)
};
struct __attribute__((packed)) Group_008E1CA0 {
    uint8_t removed_00[8];  // с 0x008E1CA0: снято 312 байт (removed.txt)
};
struct __attribute__((packed)) Group_008E1DFC {
    uint8_t removed_00[4];  // с 0x008E1DFC: снято 4452 байт (removed.txt)
};
struct __attribute__((packed)) Group_008E5498 {
    uint8_t removed_00[4];  // с 0x008E5498: снято 196 байт (removed.txt)
};
extern NFS_COPY_READONLY Rdata_008928F8 rdata_008928F8 __asm__("rdata_008928F8");
extern NFS_COPY_READONLY Rdata_00892920 rdata_00892920 __asm__("rdata_00892920");
extern NFS_COPY_READONLY Rdata_00892B50 rdata_00892B50 __asm__("rdata_00892B50");
extern NFS_COPY_READONLY Rdata_00892F00 rdata_00892F00 __asm__("rdata_00892F00");
extern NFS_COPY_READONLY Rdata_00892F0C rdata_00892F0C __asm__("rdata_00892F0C");
extern NFS_COPY_READONLY Rdata_00892F34 rdata_00892F34 __asm__("rdata_00892F34");
extern NFS_COPY_READONLY Rdata_00892F84 rdata_00892F84 __asm__("rdata_00892F84");
extern NFS_COPY_READONLY Rdata_00892F90 rdata_00892F90 __asm__("rdata_00892F90");
extern NFS_COPY_READONLY Rdata_00893C70 rdata_00893C70 __asm__("rdata_00893C70");
extern NFS_COPY_READONLY Rdata_00893C88 rdata_00893C88 __asm__("rdata_00893C88");
extern NFS_COPY_READONLY Rdata_00893C98 rdata_00893C98 __asm__("rdata_00893C98");
extern NFS_COPY_READONLY Rdata_00893CA0 rdata_00893CA0 __asm__("rdata_00893CA0");
extern NFS_COPY_READONLY Rdata_00893CB8 rdata_00893CB8 __asm__("rdata_00893CB8");
extern NFS_COPY_READONLY Rdata_00893CEC rdata_00893CEC __asm__("rdata_00893CEC");
extern NFS_COPY_READONLY Rdata_00893D08 rdata_00893D08 __asm__("rdata_00893D08");
extern NFS_COPY_READONLY Rdata_00893D20 rdata_00893D20 __asm__("rdata_00893D20");
extern NFS_COPY_READONLY float rdata_00897184 __asm__("rdata_00897184");
extern NFS_COPY_READONLY float rdata_008974A8 __asm__("rdata_008974A8");
extern NFS_COPY_READONLY Rdata_0089D414 rdata_0089D414 __asm__("rdata_0089D414");
extern NFS_COPY_READONLY Rdata_0089D428 rdata_0089D428 __asm__("rdata_0089D428");
extern NFS_COPY_READONLY float rdata_008A0E14 __asm__("rdata_008A0E14");
extern NFS_COPY_READONLY float rdata_008A0E18 __asm__("rdata_008A0E18");
extern NFS_COPY_READONLY float rdata_008A0E1C __asm__("rdata_008A0E1C");
extern NFS_COPY_READONLY float rdata_008A0E20 __asm__("rdata_008A0E20");
extern NFS_COPY_READONLY float rdata_008A0E24 __asm__("rdata_008A0E24");
extern NFS_COPY_READONLY float rdata_008A0E28 __asm__("rdata_008A0E28");
extern NFS_COPY_READONLY float rdata_008A0E2C __asm__("rdata_008A0E2C");
extern NFS_COPY_READONLY float rdata_008A0E30 __asm__("rdata_008A0E30");
extern NFS_COPY_READONLY float rdata_008A0E34 __asm__("rdata_008A0E34");
extern NFS_COPY_READONLY float rdata_008A0E38 __asm__("rdata_008A0E38");
extern NFS_COPY_READONLY float rdata_008A0E3C __asm__("rdata_008A0E3C");
extern NFS_COPY_READONLY float rdata_008A0E40 __asm__("rdata_008A0E40");
extern NFS_COPY_READONLY float rdata_008A0E44 __asm__("rdata_008A0E44");
extern NFS_COPY_READONLY float rdata_008A0E48 __asm__("rdata_008A0E48");
extern NFS_COPY_READONLY float rdata_008A0E4C __asm__("rdata_008A0E4C");
extern NFS_COPY_READONLY float rdata_008A0E54 __asm__("rdata_008A0E54");
extern NFS_COPY_READONLY float rdata_008A0E58 __asm__("rdata_008A0E58");
extern NFS_COPY_READONLY float rdata_008A0E5C __asm__("rdata_008A0E5C");
extern NFS_COPY_READONLY float rdata_008A0E60 __asm__("rdata_008A0E60");
extern NFS_COPY_READONLY float rdata_008A0E64 __asm__("rdata_008A0E64");
extern NFS_COPY_READONLY float rdata_008A0E68 __asm__("rdata_008A0E68");
extern NFS_COPY_READONLY float rdata_008A0E6C __asm__("rdata_008A0E6C");
extern NFS_COPY_READONLY float rdata_008A0E70 __asm__("rdata_008A0E70");
extern NFS_COPY_READONLY float rdata_008A0E74 __asm__("rdata_008A0E74");
extern NFS_COPY_READONLY float rdata_008A0E78 __asm__("rdata_008A0E78");
extern NFS_COPY_READONLY float rdata_008A0E7C __asm__("rdata_008A0E7C");
extern NFS_COPY_READONLY float rdata_008A0E80 __asm__("rdata_008A0E80");
extern NFS_COPY_READONLY float rdata_008A0E84 __asm__("rdata_008A0E84");
extern NFS_COPY_READONLY float rdata_008A0E88 __asm__("rdata_008A0E88");
extern NFS_COPY_READONLY float rdata_008A0E8C __asm__("rdata_008A0E8C");
extern NFS_COPY_READONLY float rdata_008A0E90 __asm__("rdata_008A0E90");
extern NFS_COPY_READONLY float rdata_008A0E94 __asm__("rdata_008A0E94");
extern NFS_COPY_READONLY float rdata_008A0E98 __asm__("rdata_008A0E98");
extern NFS_COPY_READONLY Rdata_008A0EB0 rdata_008A0EB0 __asm__("rdata_008A0EB0");
extern NFS_COPY_READONLY uint32_t rdata_008A2FAC __asm__("rdata_008A2FAC");
extern NFS_COPY_READONLY uint32_t rdata_008A2FB0 __asm__("rdata_008A2FB0");
extern NFS_COPY_READONLY Rdata_008A3320 rdata_008A3320 __asm__("rdata_008A3320");
extern NFS_COPY_READONLY Rdata_008A3338 rdata_008A3338 __asm__("rdata_008A3338");
extern NFS_COPY_READONLY Rdata_008A34E8 rdata_008A34E8 __asm__("rdata_008A34E8");
extern NFS_COPY_READONLY Rdata_008A34F8 rdata_008A34F8 __asm__("rdata_008A34F8");
extern NFS_COPY_READONLY Rdata_008A3510 rdata_008A3510 __asm__("rdata_008A3510");
extern NFS_COPY_READONLY Rdata_008A354C rdata_008A354C __asm__("rdata_008A354C");
extern NFS_COPY_READONLY Rdata_008A3704 rdata_008A3704 __asm__("rdata_008A3704");
extern NFS_COPY_READONLY Rdata_008A37C8 rdata_008A37C8 __asm__("rdata_008A37C8");
extern NFS_COPY_READONLY Rdata_008A37D8 rdata_008A37D8 __asm__("rdata_008A37D8");
extern NFS_COPY_READONLY Rdata_008A3A04 rdata_008A3A04 __asm__("rdata_008A3A04");
extern NFS_COPY_READONLY Rdata_008A3A14 rdata_008A3A14 __asm__("rdata_008A3A14");
extern NFS_COPY_READONLY Rdata_008A3A24 rdata_008A3A24 __asm__("rdata_008A3A24");
extern NFS_COPY_READONLY Rdata_008A3A50 rdata_008A3A50 __asm__("rdata_008A3A50");
extern NFS_COPY_READONLY Rdata_008A3A58 rdata_008A3A58 __asm__("rdata_008A3A58");
extern NFS_COPY_READONLY Rdata_008A3A98 rdata_008A3A98 __asm__("rdata_008A3A98");
extern NFS_COPY_READONLY Rdata_008A3AB4 rdata_008A3AB4 __asm__("rdata_008A3AB4");
extern NFS_COPY_READONLY Rdata_008A3AF0 rdata_008A3AF0 __asm__("rdata_008A3AF0");
extern NFS_COPY_READONLY Rdata_008A3BA4 rdata_008A3BA4 __asm__("rdata_008A3BA4");
extern NFS_COPY_READONLY Rdata_008A3BF4 rdata_008A3BF4 __asm__("rdata_008A3BF4");
extern NFS_COPY_READONLY Rdata_008A42EC rdata_008A42EC __asm__("rdata_008A42EC");
extern NFS_COPY_READONLY Rdata_008A47F0 rdata_008A47F0 __asm__("rdata_008A47F0");
extern NFS_COPY_READONLY Rdata_008A8FAC rdata_008A8FAC __asm__("rdata_008A8FAC");
extern NFS_COPY_READONLY Rdata_008A8FC0 rdata_008A8FC0 __asm__("rdata_008A8FC0");
extern NFS_COPY_READONLY Rdata_008A8FCC rdata_008A8FCC __asm__("rdata_008A8FCC");
extern NFS_COPY_READONLY Rdata_008A8FE4 rdata_008A8FE4 __asm__("rdata_008A8FE4");
extern NFS_COPY_READONLY Rdata_008A8FF4 rdata_008A8FF4 __asm__("rdata_008A8FF4");
extern NFS_COPY_READONLY Rdata_008A9004 rdata_008A9004 __asm__("rdata_008A9004");
extern NFS_COPY_READONLY float rdata_008A934C __asm__("rdata_008A934C");
extern NFS_COPY_READONLY Rdata_008A9A54 rdata_008A9A54 __asm__("rdata_008A9A54");
extern NFS_COPY_READONLY Rdata_008A9A64 rdata_008A9A64 __asm__("rdata_008A9A64");
extern NFS_COPY_READONLY Rdata_008AA9F0 rdata_008AA9F0 __asm__("rdata_008AA9F0");
extern NFS_COPY_READONLY Rdata_008AAA04 rdata_008AAA04 __asm__("rdata_008AAA04");
extern NFS_COPY_READONLY Rdata_008AAE90 rdata_008AAE90 __asm__("rdata_008AAE90");
extern NFS_COPY_READONLY float rdata_008AB384 __asm__("rdata_008AB384");
extern NFS_COPY_READONLY float rdata_008AFB18 __asm__("rdata_008AFB18");
extern NFS_COPY_READONLY float rdata_008AFB1C __asm__("rdata_008AFB1C");
extern NFS_COPY_READONLY float rdata_008AFB20 __asm__("rdata_008AFB20");
extern NFS_COPY_READONLY float rdata_008B2F54 __asm__("rdata_008B2F54");
extern NFS_COPY_READONLY Rdata_008B4924 rdata_008B4924 __asm__("rdata_008B4924");
extern NFS_COPY_READONLY NfsDouble rdata_008B4BB8 __asm__("rdata_008B4BB8");
extern NFS_COPY_READONLY float rdata_008B4BC0 __asm__("rdata_008B4BC0");
extern NFS_COPY_READONLY float rdata_008B4BC4 __asm__("rdata_008B4BC4");
extern NFS_COPY_READONLY Rdata_008B5B04 rdata_008B5B04 __asm__("rdata_008B5B04");
extern NFS_COPY_READONLY Rdata_008B7444 rdata_008B7444 __asm__("rdata_008B7444");
extern NFS_COPY_READONLY Rdata_008B744C rdata_008B744C __asm__("rdata_008B744C");
extern NFS_COPY_READONLY Rdata_008B7454 rdata_008B7454 __asm__("rdata_008B7454");
extern NFS_COPY_READONLY Rdata_008B7460 rdata_008B7460 __asm__("rdata_008B7460");
extern NFS_COPY_READONLY Rdata_008B7470 rdata_008B7470 __asm__("rdata_008B7470");
extern NFS_COPY_READONLY Rdata_008B747C rdata_008B747C __asm__("rdata_008B747C");
extern NFS_COPY_READONLY Rdata_008B7484 rdata_008B7484 __asm__("rdata_008B7484");
extern NFS_COPY_READONLY Rdata_008B748C rdata_008B748C __asm__("rdata_008B748C");
extern NFS_COPY_READONLY Rdata_008B7494 rdata_008B7494 __asm__("rdata_008B7494");
extern NFS_COPY_READONLY Rdata_008B74A0 rdata_008B74A0 __asm__("rdata_008B74A0");
extern NFS_COPY_READONLY Rdata_008B74B0 rdata_008B74B0 __asm__("rdata_008B74B0");
extern Data_008EB200 data_008EB200 __asm__("data_008EB200");
extern Data_008EB22C data_008EB22C __asm__("data_008EB22C");
extern Data_008EB23F data_008EB23F __asm__("data_008EB23F");
extern float data_008EE6B0 __asm__("data_008EE6B0");
extern float data_008EE6B4 __asm__("data_008EE6B4");
extern float data_008EEB08 __asm__("data_008EEB08");
extern float data_008EEB0C __asm__("data_008EEB0C");
extern float data_008EEB10 __asm__("data_008EEB10");
extern float data_008EEB14 __asm__("data_008EEB14");
extern float data_008EEB18 __asm__("data_008EEB18");
extern float data_008EEB1C __asm__("data_008EEB1C");
extern Data_008EEB20 data_008EEB20 __asm__("data_008EEB20");
extern Data_008F2930 data_008F2930 __asm__("data_008F2930");
extern Data_008F5C50 data_008F5C50 __asm__("data_008F5C50");
extern Data_008F5C70 data_008F5C70 __asm__("data_008F5C70");
extern Data_008F5C78 data_008F5C78 __asm__("data_008F5C78");
extern Data_008F5C94 data_008F5C94 __asm__("data_008F5C94");
extern Data_008F5CB4 data_008F5CB4 __asm__("data_008F5CB4");
extern uint32_t data_008F5CD4 __asm__("data_008F5CD4");
extern uint32_t data_008F5D48 __asm__("data_008F5D48");
extern Data_008F5D4C data_008F5D4C __asm__("data_008F5D4C");
extern uint32_t data_008F5D70 __asm__("data_008F5D70");
extern uint32_t data_008F66E0 __asm__("data_008F66E0");
extern Data_008F66E4 data_008F66E4 __asm__("data_008F66E4");
extern Data_008F6704 data_008F6704 __asm__("data_008F6704");
extern float data_008FAE04 __asm__("data_008FAE04");
extern float data_008FAE08 __asm__("data_008FAE08");
extern float data_008FAE0C __asm__("data_008FAE0C");
extern float data_008FAE10 __asm__("data_008FAE10");
extern float data_008FAE14 __asm__("data_008FAE14");
extern float data_008FAE18 __asm__("data_008FAE18");
extern float data_008FAE1C __asm__("data_008FAE1C");
extern Data_008FAE38 data_008FAE38 __asm__("data_008FAE38");
extern float data_009018F4 __asm__("data_009018F4");
extern float data_009018F8 __asm__("data_009018F8");
extern Data_009018FC data_009018FC __asm__("data_009018FC");
extern float data_00901908 __asm__("data_00901908");
extern Data_0090190C data_0090190C __asm__("data_0090190C");
extern float data_00901918 __asm__("data_00901918");
extern float data_0090191C __asm__("data_0090191C");
extern float data_00901920 __asm__("data_00901920");
extern float data_00901924 __asm__("data_00901924");
extern float data_00901928 __asm__("data_00901928");
extern Data_00901934 data_00901934 __asm__("data_00901934");
extern float data_00901938 __asm__("data_00901938");
extern float data_0090193C __asm__("data_0090193C");
extern Data_00905CE8 data_00905CE8 __asm__("data_00905CE8");
extern Data_0090DCB8 data_0090DCB8 __asm__("data_0090DCB8");
extern uint32_t data_0090DCC0 __asm__("data_0090DCC0");
extern uint32_t data_0090DCC4 __asm__("data_0090DCC4");
extern uint32_t data_0090DCC8 __asm__("data_0090DCC8");
extern NfsPtr data_0090DCCC __asm__("data_0090DCCC");
extern uint32_t data_0090DCD0 __asm__("data_0090DCD0");
extern uint32_t data_0090DCD4 __asm__("data_0090DCD4");
extern uint32_t data_0090DCD8 __asm__("data_0090DCD8");
extern uint32_t data_0090DCDC __asm__("data_0090DCDC");
extern uint32_t data_0090DCE0 __asm__("data_0090DCE0");
extern uint32_t data_0090DCE4 __asm__("data_0090DCE4");
extern uint32_t data_0090DCE8 __asm__("data_0090DCE8");
extern uint32_t data_0090DCEC __asm__("data_0090DCEC");
extern uint32_t data_0090DCF0 __asm__("data_0090DCF0");
extern uint32_t data_0090DCF4 __asm__("data_0090DCF4");
extern Data_0090DCF8 data_0090DCF8 __asm__("data_0090DCF8");
extern uint32_t bss_00913C3C __asm__("bss_00913C3C");
extern Bss_00913C48 bss_00913C48 __asm__("bss_00913C48");
extern uint8_t bss_0091C1A0 __asm__("bss_0091C1A0");
extern Bss_0091C1A1 bss_0091C1A1 __asm__("bss_0091C1A1");
extern uint32_t bss_0091DCA8 __asm__("bss_0091DCA8");
extern uint32_t bss_0091DCAC __asm__("bss_0091DCAC");
extern Bss_0091DCB0 bss_0091DCB0 __asm__("bss_0091DCB0");
extern uint32_t bss_0091DD7C __asm__("bss_0091DD7C");
extern NfsPtr bss_009258A4 __asm__("bss_009258A4");
extern NfsPtr bss_009258A8 __asm__("bss_009258A8");
extern NfsPtr bss_009258AC __asm__("bss_009258AC");
extern Bss_009258B0 bss_009258B0 __asm__("bss_009258B0");
extern Bss_009259C0 bss_009259C0 __asm__("bss_009259C0");
extern Bss_00925AEC bss_00925AEC __asm__("bss_00925AEC");
extern Bss_00926184 bss_00926184 __asm__("bss_00926184");
extern Bss_0092C758 bss_0092C758 __asm__("bss_0092C758");
extern Bss_0092C8F0 bss_0092C8F0 __asm__("bss_0092C8F0");
extern uint32_t bss_0093869C __asm__("bss_0093869C");
extern uint32_t bss_009386A0 __asm__("bss_009386A0");
extern uint32_t bss_009386A4 __asm__("bss_009386A4");
extern uint32_t bss_009386A8 __asm__("bss_009386A8");
extern uint32_t bss_009386B0 __asm__("bss_009386B0");
extern uint32_t bss_009386B4 __asm__("bss_009386B4");
extern uint32_t bss_009386B8 __asm__("bss_009386B8");
extern uint32_t bss_009386BC __asm__("bss_009386BC");
extern Bss_00982A90 bss_00982A90 __asm__("bss_00982A90");
extern Bss_009877C0 bss_009877C0 __asm__("bss_009877C0");
extern uint32_t bss_00988564 __asm__("bss_00988564");
extern Bss_00988E0C bss_00988E0C __asm__("bss_00988E0C");
extern uint32_t bss_00988E14 __asm__("bss_00988E14");
extern uint32_t bss_00992298 __asm__("bss_00992298");
extern uint32_t bss_0099229C __asm__("bss_0099229C");
extern uint32_t bss_009B0960 __asm__("bss_009B0960");
extern uint32_t bss_009B0964 __asm__("bss_009B0964");

// The same objects as bytes, for NFS_AT: an address of the object and
// nothing said of its type, as the address was before it had a name.
// A file names an object one way or the other, never both: two
// declarations of one symbol are two objects to GCC.
namespace raw {
extern unsigned char rdata_008928F8[] __asm__("rdata_008928F8");
extern unsigned char rdata_00892920[] __asm__("rdata_00892920");
extern unsigned char rdata_00892B50[] __asm__("rdata_00892B50");
extern unsigned char rdata_00892F00[] __asm__("rdata_00892F00");
extern unsigned char rdata_00892F0C[] __asm__("rdata_00892F0C");
extern unsigned char rdata_00892F34[] __asm__("rdata_00892F34");
extern unsigned char rdata_00892F84[] __asm__("rdata_00892F84");
extern unsigned char rdata_00892F90[] __asm__("rdata_00892F90");
extern unsigned char rdata_00893C70[] __asm__("rdata_00893C70");
extern unsigned char rdata_00893C88[] __asm__("rdata_00893C88");
extern unsigned char rdata_00893C98[] __asm__("rdata_00893C98");
extern unsigned char rdata_00893CA0[] __asm__("rdata_00893CA0");
extern unsigned char rdata_00893CB8[] __asm__("rdata_00893CB8");
extern unsigned char rdata_00893CEC[] __asm__("rdata_00893CEC");
extern unsigned char rdata_00893D08[] __asm__("rdata_00893D08");
extern unsigned char rdata_00893D20[] __asm__("rdata_00893D20");
extern unsigned char rdata_00897184[] __asm__("rdata_00897184");
extern unsigned char rdata_008974A8[] __asm__("rdata_008974A8");
extern unsigned char rdata_0089D414[] __asm__("rdata_0089D414");
extern unsigned char rdata_0089D428[] __asm__("rdata_0089D428");
extern unsigned char rdata_008A0E14[] __asm__("rdata_008A0E14");
extern unsigned char rdata_008A0E18[] __asm__("rdata_008A0E18");
extern unsigned char rdata_008A0E1C[] __asm__("rdata_008A0E1C");
extern unsigned char rdata_008A0E20[] __asm__("rdata_008A0E20");
extern unsigned char rdata_008A0E24[] __asm__("rdata_008A0E24");
extern unsigned char rdata_008A0E28[] __asm__("rdata_008A0E28");
extern unsigned char rdata_008A0E2C[] __asm__("rdata_008A0E2C");
extern unsigned char rdata_008A0E30[] __asm__("rdata_008A0E30");
extern unsigned char rdata_008A0E34[] __asm__("rdata_008A0E34");
extern unsigned char rdata_008A0E38[] __asm__("rdata_008A0E38");
extern unsigned char rdata_008A0E3C[] __asm__("rdata_008A0E3C");
extern unsigned char rdata_008A0E40[] __asm__("rdata_008A0E40");
extern unsigned char rdata_008A0E44[] __asm__("rdata_008A0E44");
extern unsigned char rdata_008A0E48[] __asm__("rdata_008A0E48");
extern unsigned char rdata_008A0E4C[] __asm__("rdata_008A0E4C");
extern unsigned char rdata_008A0E54[] __asm__("rdata_008A0E54");
extern unsigned char rdata_008A0E58[] __asm__("rdata_008A0E58");
extern unsigned char rdata_008A0E5C[] __asm__("rdata_008A0E5C");
extern unsigned char rdata_008A0E60[] __asm__("rdata_008A0E60");
extern unsigned char rdata_008A0E64[] __asm__("rdata_008A0E64");
extern unsigned char rdata_008A0E68[] __asm__("rdata_008A0E68");
extern unsigned char rdata_008A0E6C[] __asm__("rdata_008A0E6C");
extern unsigned char rdata_008A0E70[] __asm__("rdata_008A0E70");
extern unsigned char rdata_008A0E74[] __asm__("rdata_008A0E74");
extern unsigned char rdata_008A0E78[] __asm__("rdata_008A0E78");
extern unsigned char rdata_008A0E7C[] __asm__("rdata_008A0E7C");
extern unsigned char rdata_008A0E80[] __asm__("rdata_008A0E80");
extern unsigned char rdata_008A0E84[] __asm__("rdata_008A0E84");
extern unsigned char rdata_008A0E88[] __asm__("rdata_008A0E88");
extern unsigned char rdata_008A0E8C[] __asm__("rdata_008A0E8C");
extern unsigned char rdata_008A0E90[] __asm__("rdata_008A0E90");
extern unsigned char rdata_008A0E94[] __asm__("rdata_008A0E94");
extern unsigned char rdata_008A0E98[] __asm__("rdata_008A0E98");
extern unsigned char rdata_008A0EB0[] __asm__("rdata_008A0EB0");
extern unsigned char rdata_008A2FAC[] __asm__("rdata_008A2FAC");
extern unsigned char rdata_008A2FB0[] __asm__("rdata_008A2FB0");
extern unsigned char rdata_008A3320[] __asm__("rdata_008A3320");
extern unsigned char rdata_008A3338[] __asm__("rdata_008A3338");
extern unsigned char rdata_008A34E8[] __asm__("rdata_008A34E8");
extern unsigned char rdata_008A34F8[] __asm__("rdata_008A34F8");
extern unsigned char rdata_008A3510[] __asm__("rdata_008A3510");
extern unsigned char rdata_008A354C[] __asm__("rdata_008A354C");
extern unsigned char rdata_008A3704[] __asm__("rdata_008A3704");
extern unsigned char rdata_008A37C8[] __asm__("rdata_008A37C8");
extern unsigned char rdata_008A37D8[] __asm__("rdata_008A37D8");
extern unsigned char rdata_008A3A04[] __asm__("rdata_008A3A04");
extern unsigned char rdata_008A3A14[] __asm__("rdata_008A3A14");
extern unsigned char rdata_008A3A24[] __asm__("rdata_008A3A24");
extern unsigned char rdata_008A3A50[] __asm__("rdata_008A3A50");
extern unsigned char rdata_008A3A58[] __asm__("rdata_008A3A58");
extern unsigned char rdata_008A3A98[] __asm__("rdata_008A3A98");
extern unsigned char rdata_008A3AB4[] __asm__("rdata_008A3AB4");
extern unsigned char rdata_008A3AF0[] __asm__("rdata_008A3AF0");
extern unsigned char rdata_008A3BA4[] __asm__("rdata_008A3BA4");
extern unsigned char rdata_008A3BF4[] __asm__("rdata_008A3BF4");
extern unsigned char rdata_008A42EC[] __asm__("rdata_008A42EC");
extern unsigned char rdata_008A47F0[] __asm__("rdata_008A47F0");
extern unsigned char rdata_008A8FAC[] __asm__("rdata_008A8FAC");
extern unsigned char rdata_008A8FC0[] __asm__("rdata_008A8FC0");
extern unsigned char rdata_008A8FCC[] __asm__("rdata_008A8FCC");
extern unsigned char rdata_008A8FE4[] __asm__("rdata_008A8FE4");
extern unsigned char rdata_008A8FF4[] __asm__("rdata_008A8FF4");
extern unsigned char rdata_008A9004[] __asm__("rdata_008A9004");
extern unsigned char rdata_008A934C[] __asm__("rdata_008A934C");
extern unsigned char rdata_008A9A54[] __asm__("rdata_008A9A54");
extern unsigned char rdata_008A9A64[] __asm__("rdata_008A9A64");
extern unsigned char rdata_008AA9F0[] __asm__("rdata_008AA9F0");
extern unsigned char rdata_008AAA04[] __asm__("rdata_008AAA04");
extern unsigned char rdata_008AAE90[] __asm__("rdata_008AAE90");
extern unsigned char rdata_008AB384[] __asm__("rdata_008AB384");
extern unsigned char rdata_008AFB18[] __asm__("rdata_008AFB18");
extern unsigned char rdata_008AFB1C[] __asm__("rdata_008AFB1C");
extern unsigned char rdata_008AFB20[] __asm__("rdata_008AFB20");
extern unsigned char rdata_008B2F54[] __asm__("rdata_008B2F54");
extern unsigned char rdata_008B4924[] __asm__("rdata_008B4924");
extern unsigned char rdata_008B4BB8[] __asm__("rdata_008B4BB8");
extern unsigned char rdata_008B4BC0[] __asm__("rdata_008B4BC0");
extern unsigned char rdata_008B4BC4[] __asm__("rdata_008B4BC4");
extern unsigned char rdata_008B5B04[] __asm__("rdata_008B5B04");
extern unsigned char rdata_008B7444[] __asm__("rdata_008B7444");
extern unsigned char rdata_008B744C[] __asm__("rdata_008B744C");
extern unsigned char rdata_008B7454[] __asm__("rdata_008B7454");
extern unsigned char rdata_008B7460[] __asm__("rdata_008B7460");
extern unsigned char rdata_008B7470[] __asm__("rdata_008B7470");
extern unsigned char rdata_008B747C[] __asm__("rdata_008B747C");
extern unsigned char rdata_008B7484[] __asm__("rdata_008B7484");
extern unsigned char rdata_008B748C[] __asm__("rdata_008B748C");
extern unsigned char rdata_008B7494[] __asm__("rdata_008B7494");
extern unsigned char rdata_008B74A0[] __asm__("rdata_008B74A0");
extern unsigned char rdata_008B74B0[] __asm__("rdata_008B74B0");
extern unsigned char data_008EB200[] __asm__("data_008EB200");
extern unsigned char data_008EB22C[] __asm__("data_008EB22C");
extern unsigned char data_008EB23F[] __asm__("data_008EB23F");
extern unsigned char data_008EE6B0[] __asm__("data_008EE6B0");
extern unsigned char data_008EE6B4[] __asm__("data_008EE6B4");
extern unsigned char data_008EEB08[] __asm__("data_008EEB08");
extern unsigned char data_008EEB0C[] __asm__("data_008EEB0C");
extern unsigned char data_008EEB10[] __asm__("data_008EEB10");
extern unsigned char data_008EEB14[] __asm__("data_008EEB14");
extern unsigned char data_008EEB18[] __asm__("data_008EEB18");
extern unsigned char data_008EEB1C[] __asm__("data_008EEB1C");
extern unsigned char data_008EEB20[] __asm__("data_008EEB20");
extern unsigned char data_008F2930[] __asm__("data_008F2930");
extern unsigned char data_008F5C50[] __asm__("data_008F5C50");
extern unsigned char data_008F5C70[] __asm__("data_008F5C70");
extern unsigned char data_008F5C78[] __asm__("data_008F5C78");
extern unsigned char data_008F5C94[] __asm__("data_008F5C94");
extern unsigned char data_008F5CB4[] __asm__("data_008F5CB4");
extern unsigned char data_008F5CD4[] __asm__("data_008F5CD4");
extern unsigned char data_008F5D48[] __asm__("data_008F5D48");
extern unsigned char data_008F5D4C[] __asm__("data_008F5D4C");
extern unsigned char data_008F5D70[] __asm__("data_008F5D70");
extern unsigned char data_008F66E0[] __asm__("data_008F66E0");
extern unsigned char data_008F66E4[] __asm__("data_008F66E4");
extern unsigned char data_008F6704[] __asm__("data_008F6704");
extern unsigned char data_008FAE04[] __asm__("data_008FAE04");
extern unsigned char data_008FAE08[] __asm__("data_008FAE08");
extern unsigned char data_008FAE0C[] __asm__("data_008FAE0C");
extern unsigned char data_008FAE10[] __asm__("data_008FAE10");
extern unsigned char data_008FAE14[] __asm__("data_008FAE14");
extern unsigned char data_008FAE18[] __asm__("data_008FAE18");
extern unsigned char data_008FAE1C[] __asm__("data_008FAE1C");
extern unsigned char data_008FAE20[] __asm__("data_008FAE20");
extern unsigned char data_008FAE38[] __asm__("data_008FAE38");
extern unsigned char data_009018F4[] __asm__("data_009018F4");
extern unsigned char data_009018F8[] __asm__("data_009018F8");
extern unsigned char data_009018FC[] __asm__("data_009018FC");
extern unsigned char data_00901908[] __asm__("data_00901908");
extern unsigned char data_0090190C[] __asm__("data_0090190C");
extern unsigned char data_00901918[] __asm__("data_00901918");
extern unsigned char data_0090191C[] __asm__("data_0090191C");
extern unsigned char data_00901920[] __asm__("data_00901920");
extern unsigned char data_00901924[] __asm__("data_00901924");
extern unsigned char data_00901928[] __asm__("data_00901928");
extern unsigned char data_00901934[] __asm__("data_00901934");
extern unsigned char data_00901938[] __asm__("data_00901938");
extern unsigned char data_0090193C[] __asm__("data_0090193C");
extern unsigned char data_00905CE8[] __asm__("data_00905CE8");
extern unsigned char data_0090DCB8[] __asm__("data_0090DCB8");
extern unsigned char data_0090DCC0[] __asm__("data_0090DCC0");
extern unsigned char data_0090DCC4[] __asm__("data_0090DCC4");
extern unsigned char data_0090DCC8[] __asm__("data_0090DCC8");
extern unsigned char data_0090DCCC[] __asm__("data_0090DCCC");
extern unsigned char data_0090DCD0[] __asm__("data_0090DCD0");
extern unsigned char data_0090DCD4[] __asm__("data_0090DCD4");
extern unsigned char data_0090DCD8[] __asm__("data_0090DCD8");
extern unsigned char data_0090DCDC[] __asm__("data_0090DCDC");
extern unsigned char data_0090DCE0[] __asm__("data_0090DCE0");
extern unsigned char data_0090DCE4[] __asm__("data_0090DCE4");
extern unsigned char data_0090DCE8[] __asm__("data_0090DCE8");
extern unsigned char data_0090DCEC[] __asm__("data_0090DCEC");
extern unsigned char data_0090DCF0[] __asm__("data_0090DCF0");
extern unsigned char data_0090DCF4[] __asm__("data_0090DCF4");
extern unsigned char data_0090DCF8[] __asm__("data_0090DCF8");
extern unsigned char bss_00913C3C[] __asm__("bss_00913C3C");
extern unsigned char bss_00913C48[] __asm__("bss_00913C48");
extern unsigned char bss_0091C1A0[] __asm__("bss_0091C1A0");
extern unsigned char bss_0091C1A1[] __asm__("bss_0091C1A1");
extern unsigned char bss_0091DCA8[] __asm__("bss_0091DCA8");
extern unsigned char bss_0091DCAC[] __asm__("bss_0091DCAC");
extern unsigned char bss_0091DCB0[] __asm__("bss_0091DCB0");
extern unsigned char bss_0091DD7C[] __asm__("bss_0091DD7C");
extern unsigned char bss_009258A4[] __asm__("bss_009258A4");
extern unsigned char bss_009258A8[] __asm__("bss_009258A8");
extern unsigned char bss_009258AC[] __asm__("bss_009258AC");
extern unsigned char bss_009258B0[] __asm__("bss_009258B0");
extern unsigned char bss_009259C0[] __asm__("bss_009259C0");
extern unsigned char bss_00925AEC[] __asm__("bss_00925AEC");
extern unsigned char bss_00926184[] __asm__("bss_00926184");
extern unsigned char bss_0092C758[] __asm__("bss_0092C758");
extern unsigned char bss_0092C8F0[] __asm__("bss_0092C8F0");
extern unsigned char bss_0093869C[] __asm__("bss_0093869C");
extern unsigned char bss_009386A0[] __asm__("bss_009386A0");
extern unsigned char bss_009386A4[] __asm__("bss_009386A4");
extern unsigned char bss_009386A8[] __asm__("bss_009386A8");
extern unsigned char bss_009386B0[] __asm__("bss_009386B0");
extern unsigned char bss_009386B4[] __asm__("bss_009386B4");
extern unsigned char bss_009386B8[] __asm__("bss_009386B8");
extern unsigned char bss_009386BC[] __asm__("bss_009386BC");
extern unsigned char bss_00982A90[] __asm__("bss_00982A90");
extern unsigned char bss_009877C0[] __asm__("bss_009877C0");
extern unsigned char bss_00988564[] __asm__("bss_00988564");
extern unsigned char bss_00988E0C[] __asm__("bss_00988E0C");
extern unsigned char bss_00988E14[] __asm__("bss_00988E14");
extern unsigned char bss_00992298[] __asm__("bss_00992298");
extern unsigned char bss_0099229C[] __asm__("bss_0099229C");
extern unsigned char bss_009B0960[] __asm__("bss_009B0960");
extern unsigned char bss_009B0964[] __asm__("bss_009B0964");
}  // namespace raw

// The original's address of each label: the label is the address.
namespace at {
inline constexpr unsigned rdata_008928F8 = 0x008928F8u;
inline constexpr unsigned rdata_00892920 = 0x00892920u;
inline constexpr unsigned rdata_00892B50 = 0x00892B50u;
inline constexpr unsigned rdata_00892F00 = 0x00892F00u;
inline constexpr unsigned rdata_00892F0C = 0x00892F0Cu;
inline constexpr unsigned rdata_00892F34 = 0x00892F34u;
inline constexpr unsigned rdata_00892F84 = 0x00892F84u;
inline constexpr unsigned rdata_00892F90 = 0x00892F90u;
inline constexpr unsigned rdata_00893C70 = 0x00893C70u;
inline constexpr unsigned rdata_00893C88 = 0x00893C88u;
inline constexpr unsigned rdata_00893C98 = 0x00893C98u;
inline constexpr unsigned rdata_00893CA0 = 0x00893CA0u;
inline constexpr unsigned rdata_00893CB8 = 0x00893CB8u;
inline constexpr unsigned rdata_00893CEC = 0x00893CECu;
inline constexpr unsigned rdata_00893D08 = 0x00893D08u;
inline constexpr unsigned rdata_00893D20 = 0x00893D20u;
inline constexpr unsigned rdata_00897184 = 0x00897184u;
inline constexpr unsigned rdata_008974A8 = 0x008974A8u;
inline constexpr unsigned rdata_0089D414 = 0x0089D414u;
inline constexpr unsigned rdata_0089D428 = 0x0089D428u;
inline constexpr unsigned rdata_008A0E14 = 0x008A0E14u;
inline constexpr unsigned rdata_008A0E18 = 0x008A0E18u;
inline constexpr unsigned rdata_008A0E1C = 0x008A0E1Cu;
inline constexpr unsigned rdata_008A0E20 = 0x008A0E20u;
inline constexpr unsigned rdata_008A0E24 = 0x008A0E24u;
inline constexpr unsigned rdata_008A0E28 = 0x008A0E28u;
inline constexpr unsigned rdata_008A0E2C = 0x008A0E2Cu;
inline constexpr unsigned rdata_008A0E30 = 0x008A0E30u;
inline constexpr unsigned rdata_008A0E34 = 0x008A0E34u;
inline constexpr unsigned rdata_008A0E38 = 0x008A0E38u;
inline constexpr unsigned rdata_008A0E3C = 0x008A0E3Cu;
inline constexpr unsigned rdata_008A0E40 = 0x008A0E40u;
inline constexpr unsigned rdata_008A0E44 = 0x008A0E44u;
inline constexpr unsigned rdata_008A0E48 = 0x008A0E48u;
inline constexpr unsigned rdata_008A0E4C = 0x008A0E4Cu;
inline constexpr unsigned rdata_008A0E54 = 0x008A0E54u;
inline constexpr unsigned rdata_008A0E58 = 0x008A0E58u;
inline constexpr unsigned rdata_008A0E5C = 0x008A0E5Cu;
inline constexpr unsigned rdata_008A0E60 = 0x008A0E60u;
inline constexpr unsigned rdata_008A0E64 = 0x008A0E64u;
inline constexpr unsigned rdata_008A0E68 = 0x008A0E68u;
inline constexpr unsigned rdata_008A0E6C = 0x008A0E6Cu;
inline constexpr unsigned rdata_008A0E70 = 0x008A0E70u;
inline constexpr unsigned rdata_008A0E74 = 0x008A0E74u;
inline constexpr unsigned rdata_008A0E78 = 0x008A0E78u;
inline constexpr unsigned rdata_008A0E7C = 0x008A0E7Cu;
inline constexpr unsigned rdata_008A0E80 = 0x008A0E80u;
inline constexpr unsigned rdata_008A0E84 = 0x008A0E84u;
inline constexpr unsigned rdata_008A0E88 = 0x008A0E88u;
inline constexpr unsigned rdata_008A0E8C = 0x008A0E8Cu;
inline constexpr unsigned rdata_008A0E90 = 0x008A0E90u;
inline constexpr unsigned rdata_008A0E94 = 0x008A0E94u;
inline constexpr unsigned rdata_008A0E98 = 0x008A0E98u;
inline constexpr unsigned rdata_008A0EB0 = 0x008A0EB0u;
inline constexpr unsigned rdata_008A2FAC = 0x008A2FACu;
inline constexpr unsigned rdata_008A2FB0 = 0x008A2FB0u;
inline constexpr unsigned rdata_008A3320 = 0x008A3320u;
inline constexpr unsigned rdata_008A3338 = 0x008A3338u;
inline constexpr unsigned rdata_008A34E8 = 0x008A34E8u;
inline constexpr unsigned rdata_008A34F8 = 0x008A34F8u;
inline constexpr unsigned rdata_008A3510 = 0x008A3510u;
inline constexpr unsigned rdata_008A354C = 0x008A354Cu;
inline constexpr unsigned rdata_008A3704 = 0x008A3704u;
inline constexpr unsigned rdata_008A37C8 = 0x008A37C8u;
inline constexpr unsigned rdata_008A37D8 = 0x008A37D8u;
inline constexpr unsigned rdata_008A3A04 = 0x008A3A04u;
inline constexpr unsigned rdata_008A3A14 = 0x008A3A14u;
inline constexpr unsigned rdata_008A3A24 = 0x008A3A24u;
inline constexpr unsigned rdata_008A3A50 = 0x008A3A50u;
inline constexpr unsigned rdata_008A3A58 = 0x008A3A58u;
inline constexpr unsigned rdata_008A3A98 = 0x008A3A98u;
inline constexpr unsigned rdata_008A3AB4 = 0x008A3AB4u;
inline constexpr unsigned rdata_008A3AF0 = 0x008A3AF0u;
inline constexpr unsigned rdata_008A3BA4 = 0x008A3BA4u;
inline constexpr unsigned rdata_008A3BF4 = 0x008A3BF4u;
inline constexpr unsigned rdata_008A42EC = 0x008A42ECu;
inline constexpr unsigned rdata_008A47F0 = 0x008A47F0u;
inline constexpr unsigned rdata_008A8FAC = 0x008A8FACu;
inline constexpr unsigned rdata_008A8FC0 = 0x008A8FC0u;
inline constexpr unsigned rdata_008A8FCC = 0x008A8FCCu;
inline constexpr unsigned rdata_008A8FE4 = 0x008A8FE4u;
inline constexpr unsigned rdata_008A8FF4 = 0x008A8FF4u;
inline constexpr unsigned rdata_008A9004 = 0x008A9004u;
inline constexpr unsigned rdata_008A934C = 0x008A934Cu;
inline constexpr unsigned rdata_008A9A54 = 0x008A9A54u;
inline constexpr unsigned rdata_008A9A64 = 0x008A9A64u;
inline constexpr unsigned rdata_008AA9F0 = 0x008AA9F0u;
inline constexpr unsigned rdata_008AAA04 = 0x008AAA04u;
inline constexpr unsigned rdata_008AAE90 = 0x008AAE90u;
inline constexpr unsigned rdata_008AB384 = 0x008AB384u;
inline constexpr unsigned rdata_008AFB18 = 0x008AFB18u;
inline constexpr unsigned rdata_008AFB1C = 0x008AFB1Cu;
inline constexpr unsigned rdata_008AFB20 = 0x008AFB20u;
inline constexpr unsigned rdata_008B2F54 = 0x008B2F54u;
inline constexpr unsigned rdata_008B4924 = 0x008B4924u;
inline constexpr unsigned rdata_008B4BB8 = 0x008B4BB8u;
inline constexpr unsigned rdata_008B4BC0 = 0x008B4BC0u;
inline constexpr unsigned rdata_008B4BC4 = 0x008B4BC4u;
inline constexpr unsigned rdata_008B5B04 = 0x008B5B04u;
inline constexpr unsigned rdata_008B7444 = 0x008B7444u;
inline constexpr unsigned rdata_008B744C = 0x008B744Cu;
inline constexpr unsigned rdata_008B7454 = 0x008B7454u;
inline constexpr unsigned rdata_008B7460 = 0x008B7460u;
inline constexpr unsigned rdata_008B7470 = 0x008B7470u;
inline constexpr unsigned rdata_008B747C = 0x008B747Cu;
inline constexpr unsigned rdata_008B7484 = 0x008B7484u;
inline constexpr unsigned rdata_008B748C = 0x008B748Cu;
inline constexpr unsigned rdata_008B7494 = 0x008B7494u;
inline constexpr unsigned rdata_008B74A0 = 0x008B74A0u;
inline constexpr unsigned rdata_008B74B0 = 0x008B74B0u;
inline constexpr unsigned data_008EB200 = 0x008EB200u;
inline constexpr unsigned data_008EB22C = 0x008EB22Cu;
inline constexpr unsigned data_008EB23F = 0x008EB23Fu;
inline constexpr unsigned data_008EE6B0 = 0x008EE6B0u;
inline constexpr unsigned data_008EE6B4 = 0x008EE6B4u;
inline constexpr unsigned data_008EEB08 = 0x008EEB08u;
inline constexpr unsigned data_008EEB0C = 0x008EEB0Cu;
inline constexpr unsigned data_008EEB10 = 0x008EEB10u;
inline constexpr unsigned data_008EEB14 = 0x008EEB14u;
inline constexpr unsigned data_008EEB18 = 0x008EEB18u;
inline constexpr unsigned data_008EEB1C = 0x008EEB1Cu;
inline constexpr unsigned data_008EEB20 = 0x008EEB20u;
inline constexpr unsigned data_008F2930 = 0x008F2930u;
inline constexpr unsigned data_008F5C50 = 0x008F5C50u;
inline constexpr unsigned data_008F5C70 = 0x008F5C70u;
inline constexpr unsigned data_008F5C78 = 0x008F5C78u;
inline constexpr unsigned data_008F5C94 = 0x008F5C94u;
inline constexpr unsigned data_008F5CB4 = 0x008F5CB4u;
inline constexpr unsigned data_008F5CD4 = 0x008F5CD4u;
inline constexpr unsigned data_008F5D48 = 0x008F5D48u;
inline constexpr unsigned data_008F5D4C = 0x008F5D4Cu;
inline constexpr unsigned data_008F5D70 = 0x008F5D70u;
inline constexpr unsigned data_008F66E0 = 0x008F66E0u;
inline constexpr unsigned data_008F66E4 = 0x008F66E4u;
inline constexpr unsigned data_008F6704 = 0x008F6704u;
inline constexpr unsigned data_008FAE04 = 0x008FAE04u;
inline constexpr unsigned data_008FAE08 = 0x008FAE08u;
inline constexpr unsigned data_008FAE0C = 0x008FAE0Cu;
inline constexpr unsigned data_008FAE10 = 0x008FAE10u;
inline constexpr unsigned data_008FAE14 = 0x008FAE14u;
inline constexpr unsigned data_008FAE18 = 0x008FAE18u;
inline constexpr unsigned data_008FAE1C = 0x008FAE1Cu;
inline constexpr unsigned data_008FAE20 = 0x008FAE20u;
inline constexpr unsigned data_008FAE38 = 0x008FAE38u;
inline constexpr unsigned data_009018F4 = 0x009018F4u;
inline constexpr unsigned data_009018F8 = 0x009018F8u;
inline constexpr unsigned data_009018FC = 0x009018FCu;
inline constexpr unsigned data_00901908 = 0x00901908u;
inline constexpr unsigned data_0090190C = 0x0090190Cu;
inline constexpr unsigned data_00901918 = 0x00901918u;
inline constexpr unsigned data_0090191C = 0x0090191Cu;
inline constexpr unsigned data_00901920 = 0x00901920u;
inline constexpr unsigned data_00901924 = 0x00901924u;
inline constexpr unsigned data_00901928 = 0x00901928u;
inline constexpr unsigned data_00901934 = 0x00901934u;
inline constexpr unsigned data_00901938 = 0x00901938u;
inline constexpr unsigned data_0090193C = 0x0090193Cu;
inline constexpr unsigned data_00905CE8 = 0x00905CE8u;
inline constexpr unsigned data_0090DCB8 = 0x0090DCB8u;
inline constexpr unsigned data_0090DCC0 = 0x0090DCC0u;
inline constexpr unsigned data_0090DCC4 = 0x0090DCC4u;
inline constexpr unsigned data_0090DCC8 = 0x0090DCC8u;
inline constexpr unsigned data_0090DCCC = 0x0090DCCCu;
inline constexpr unsigned data_0090DCD0 = 0x0090DCD0u;
inline constexpr unsigned data_0090DCD4 = 0x0090DCD4u;
inline constexpr unsigned data_0090DCD8 = 0x0090DCD8u;
inline constexpr unsigned data_0090DCDC = 0x0090DCDCu;
inline constexpr unsigned data_0090DCE0 = 0x0090DCE0u;
inline constexpr unsigned data_0090DCE4 = 0x0090DCE4u;
inline constexpr unsigned data_0090DCE8 = 0x0090DCE8u;
inline constexpr unsigned data_0090DCEC = 0x0090DCECu;
inline constexpr unsigned data_0090DCF0 = 0x0090DCF0u;
inline constexpr unsigned data_0090DCF4 = 0x0090DCF4u;
inline constexpr unsigned data_0090DCF8 = 0x0090DCF8u;
inline constexpr unsigned bss_00913C3C = 0x00913C3Cu;
inline constexpr unsigned bss_00913C48 = 0x00913C48u;
inline constexpr unsigned bss_0091C1A0 = 0x0091C1A0u;
inline constexpr unsigned bss_0091C1A1 = 0x0091C1A1u;
inline constexpr unsigned bss_0091DCA8 = 0x0091DCA8u;
inline constexpr unsigned bss_0091DCAC = 0x0091DCACu;
inline constexpr unsigned bss_0091DCB0 = 0x0091DCB0u;
inline constexpr unsigned bss_0091DD7C = 0x0091DD7Cu;
inline constexpr unsigned bss_009258A4 = 0x009258A4u;
inline constexpr unsigned bss_009258A8 = 0x009258A8u;
inline constexpr unsigned bss_009258AC = 0x009258ACu;
inline constexpr unsigned bss_009258B0 = 0x009258B0u;
inline constexpr unsigned bss_009259C0 = 0x009259C0u;
inline constexpr unsigned bss_00925AEC = 0x00925AECu;
inline constexpr unsigned bss_00926184 = 0x00926184u;
inline constexpr unsigned bss_0092C758 = 0x0092C758u;
inline constexpr unsigned bss_0092C8F0 = 0x0092C8F0u;
inline constexpr unsigned bss_0093869C = 0x0093869Cu;
inline constexpr unsigned bss_009386A0 = 0x009386A0u;
inline constexpr unsigned bss_009386A4 = 0x009386A4u;
inline constexpr unsigned bss_009386A8 = 0x009386A8u;
inline constexpr unsigned bss_009386B0 = 0x009386B0u;
inline constexpr unsigned bss_009386B4 = 0x009386B4u;
inline constexpr unsigned bss_009386B8 = 0x009386B8u;
inline constexpr unsigned bss_009386BC = 0x009386BCu;
inline constexpr unsigned bss_00982A90 = 0x00982A90u;
inline constexpr unsigned bss_009877C0 = 0x009877C0u;
inline constexpr unsigned bss_00988564 = 0x00988564u;
inline constexpr unsigned bss_00988E0C = 0x00988E0Cu;
inline constexpr unsigned bss_00988E14 = 0x00988E14u;
inline constexpr unsigned bss_00992298 = 0x00992298u;
inline constexpr unsigned bss_0099229C = 0x0099229Cu;
inline constexpr unsigned bss_009B0960 = 0x009B0960u;
inline constexpr unsigned bss_009B0964 = 0x009B0964u;
}  // namespace at

// 0x008CC134: ecar constructor cleanup and FuncInfo at +8.
struct __attribute__((packed)) Rdata_008CC134 {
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
static_assert(sizeof(Rdata_008CC134) == 36);
static_assert(offsetof(Rdata_008CC134, magic) == 8);
static_assert(offsetof(Rdata_008CC134, unwind_map) == 16);
extern NFS_COPY_READONLY Rdata_008CC134 NFS_COPY_NAME(rdata_008CC134);

// 0x008CC158: camerainfo constructor cleanup and FuncInfo at +8.
struct __attribute__((packed)) Rdata_008CC158 {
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
static_assert(sizeof(Rdata_008CC158) == 36);
static_assert(offsetof(Rdata_008CC158, magic) == 8);
static_assert(offsetof(Rdata_008CC158, unwind_map) == 16);
extern NFS_COPY_READONLY Rdata_008CC158 NFS_COPY_NAME(rdata_008CC158);

// 0x008DDD98: Behavior constructor unwind action and FuncInfo at +8.
struct __attribute__((packed)) Rdata_008DDD98 {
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
static_assert(sizeof(Rdata_008DDD98) == 36);
static_assert(offsetof(Rdata_008DDD98, magic) == 8);
static_assert(offsetof(Rdata_008DDD98, unwind_map) == 16);
extern NFS_COPY_READONLY Rdata_008DDD98 NFS_COPY_NAME(rdata_008DDD98);


// 0x008CEE7C: pvehicle constructor cleanup and FuncInfo at +8.
struct __attribute__((packed)) Rdata_008CEE7C {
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
static_assert(sizeof(Rdata_008CEE7C) == 36);
static_assert(offsetof(Rdata_008CEE7C, magic) == 8);
static_assert(offsetof(Rdata_008CEE7C, unwind_map) == 16);
extern NFS_COPY_READONLY Rdata_008CEE7C NFS_COPY_NAME(rdata_008CEE7C);


// 0x008DFEA4: pvehicle default-bind cleanup and FuncInfo at +8.
struct __attribute__((packed)) Rdata_008DFEA4 {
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
static_assert(sizeof(Rdata_008DFEA4) == 36);
static_assert(offsetof(Rdata_008DFEA4, magic) == 8);
static_assert(offsetof(Rdata_008DFEA4, unwind_map) == 16);
extern NFS_COPY_READONLY Rdata_008DFEA4 NFS_COPY_NAME(rdata_008DFEA4);

}  // namespace nfs::copy
