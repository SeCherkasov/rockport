// The objects of the copy of the original's data owned by `lua`, by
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
struct __attribute__((packed)) Bss_0091E0BC {
    uint32_t unk_00;
    uint32_t unk_04;
    uint32_t unk_08;
};
struct __attribute__((packed)) Bss_0091E140 {
    uint8_t unk_00;
    uint8_t unk_01[3];
};
using Data_008F5E80 = uint32_t[48];
struct __attribute__((packed)) Rdata_00894938 {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_00897730 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_0089E520 {
    char field_00[10];
    uint8_t unk_0A[2];
};
using Rdata_008A3A70 = char[12];
struct __attribute__((packed)) Rdata_008A3C00 {
    char field_00[14];
    uint8_t unk_0E[2];
    uint32_t unk_10[19];
    uint32_t field_5C;
    float field_60;
};
struct __attribute__((packed)) Rdata_008A3C64 {
    char field_00[9];
    uint8_t unk_09[3];
    uint32_t unk_0C[6];
};
struct __attribute__((packed)) Rdata_008A3CAC {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008A3CB4 {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_008A3CC0 {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_008A3CC8 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008A3CD0 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008A3CD8 {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_008A3CE4 {
    char field_00[8];
    uint32_t unk_08;
    uint32_t unk_0C;
};
struct __attribute__((packed)) Rdata_008A3CF4 {
    char field_00[7];
    uint8_t unk_07[1];
    uint32_t unk_08;
};
struct __attribute__((packed)) Rdata_008A3D00 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008A3D08 {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_008A3D10 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008A3D18 {
    char field_00[7];
    uint8_t unk_07[1];
    uint32_t unk_08;
};
struct __attribute__((packed)) Rdata_008A3D24 {
    char field_00[5];
    uint8_t unk_05[3];
    uint32_t unk_08;
};
struct __attribute__((packed)) Rdata_008A3EBC {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_008A3EC8 {
    char field_00[10];
    uint8_t unk_0A[2];
    uint32_t unk_0C;
};
struct __attribute__((packed)) Rdata_008A3ED8 {
    char field_00[30];
    uint8_t unk_1E[2];
};
struct __attribute__((packed)) Rdata_008A3EF8 {
    char field_00[33];
    uint8_t unk_21[2];
    uint8_t field_23;
};
struct __attribute__((packed)) Rdata_008A3F1C {
    char field_00[15];
    uint8_t unk_0F;
};
using Rdata_008A3F2C = char[8];
struct __attribute__((packed)) Rdata_008A3F34 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008A3F3C {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_008A3F44 {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_008A3F50 {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_008A3F58 {
    char field_00[6];
    uint8_t unk_06[2];
};
using Rdata_008A3F60 = char[8];
struct __attribute__((packed)) Rdata_008A3F68 {
    char field_00[9];
    uint8_t unk_09[3];
};
using Rdata_008A3F74 = char[12];
using Rdata_008A3F80 = char[12];
struct __attribute__((packed)) Rdata_008A3F8C {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_008A3F98 {
    char field_00[7];
    uint8_t unk_07[1];
};
using Rdata_008A3FA0 = char[8];
using Rdata_008A3FA8 = char[12];
struct __attribute__((packed)) Rdata_008A3FC0 {
    char field_00[5];
    uint8_t unk_05[2];
};
struct __attribute__((packed)) Rdata_008A3FC7 {
    uint8_t unk_00[1];
    uint32_t unk_01[64];
};
struct __attribute__((packed)) Group_008A3FC0 {
    Rdata_008A3FC0 rdata_008A3FC0;
    Rdata_008A3FC7 rdata_008A3FC7;
};
struct __attribute__((packed)) Rdata_008A40CA {
    uint8_t unk_00;
    uint8_t unk_01[1];
};
struct __attribute__((packed)) Group_008A40C8 {
    uint16_t rdata_008A40C8;
    Rdata_008A40CA rdata_008A40CA;
};
struct __attribute__((packed)) Rdata_008A40CC {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_008A40DC {
    char field_00[15];
    uint8_t field_0F;
};
struct __attribute__((packed)) Rdata_008A40EC {
    char field_00[19];
    uint8_t unk_13;
};
struct __attribute__((packed)) Rdata_008A4100 {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_008A4114 {
    char field_00[23];
    uint8_t unk_17[1];
};
struct __attribute__((packed)) Rdata_008A412C {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_008A4138 {
    char field_00[16];
    uint8_t field_10;
    uint8_t field_11;
    uint8_t field_12;
    uint8_t field_13;
};
struct __attribute__((packed)) Rdata_008A4158 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008A4160 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008A4168 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_008A4178 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008A4180 {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_008A4188 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008A4190 {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_008A4198 {
    char field_00[35];
    uint8_t unk_23[1];
};
struct __attribute__((packed)) Rdata_008A41BC {
    char field_00[25];
    uint8_t unk_19[3];
};
using Rdata_008A41D8 = char[12];
struct __attribute__((packed)) Rdata_008A41E4 {
    char field_00[22];
    uint8_t unk_16[2];
};
struct __attribute__((packed)) Rdata_008A41FC {
    char field_00[5];
    uint8_t unk_05[3];
    uint32_t unk_08;
    uint32_t unk_0C;
};
struct __attribute__((packed)) Rdata_008A420C {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_008A4214 {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_008A4228 {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_008A423C {
    char field_00[41];
    uint8_t unk_29[3];
};
struct __attribute__((packed)) Rdata_008A4268 {
    char field_00[6];
    uint8_t unk_06[1];
    uint8_t field_07[5];
};
struct __attribute__((packed)) Rdata_008A4274 {
    char field_00[5];
    uint8_t unk_05[3];
};
using Rdata_008A427C = char[28];
struct __attribute__((packed)) Rdata_008A4298 {
    char field_00[29];
    uint8_t unk_1D[3];
};
struct __attribute__((packed)) Rdata_008A42B8 {
    char field_00[37];
    uint8_t unk_25[3];
};
struct __attribute__((packed)) Rdata_008A42E0 {
    char field_00[10];
    uint8_t unk_0A[2];
};
using Rdata_008A42F4 = char[32];
struct __attribute__((packed)) Rdata_008A4314 {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_008A4328 {
    char field_00[21];
    uint8_t unk_15[2];
    uint8_t field_17;
};
struct __attribute__((packed)) Rdata_008A4340 {
    char field_00[10];
    uint8_t unk_0A;
    uint8_t field_0B;
};
struct __attribute__((packed)) Rdata_008A434C {
    char field_00[26];
    uint8_t unk_1A;
    uint8_t field_1B;
};
struct __attribute__((packed)) Rdata_008A4368 {
    char field_00[51];
    uint8_t field_33;
};
struct __attribute__((packed)) Rdata_008A439C {
    char field_00[39];
    uint8_t field_27;
};
struct __attribute__((packed)) Rdata_008A43C4 {
    char field_00[23];
    uint8_t unk_17;
};
struct __attribute__((packed)) Rdata_008A43DC {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008A43E4 {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_008A43F0 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008A43F8 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008A4400 {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_008A4408 {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_008A4410 {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_008A4418 {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_008A4420 {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_008A4428 {
    char field_00[6];
    uint8_t unk_06[1];
    uint8_t field_07;
};
struct __attribute__((packed)) Rdata_008A4430 {
    char field_00[5];
    uint8_t unk_05[2];
    uint8_t field_07;
};
struct __attribute__((packed)) Rdata_008A4438 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008A4440 {
    char field_00[5];
    uint8_t unk_05[2];
    uint8_t field_07;
};
struct __attribute__((packed)) Rdata_008A4448 {
    char field_00[11];
    uint8_t field_0B;
};
struct __attribute__((packed)) Rdata_008A4454 {
    char field_00[8];
    NfsPtr field_08[15];
};
struct __attribute__((packed)) Rdata_008A4498 {
    char field_00[29];
    uint8_t unk_1D[2];
    uint8_t field_1F;
};
struct __attribute__((packed)) Rdata_008A44B8 {
    char field_00[18];
    uint8_t unk_12;
    uint8_t field_13;
};
struct __attribute__((packed)) Rdata_008A44CC {
    char field_00[42];
    uint8_t unk_2A;
    uint8_t field_2B;
};
struct __attribute__((packed)) Rdata_008A44F8 {
    char field_00[29];
    uint8_t unk_1D[2];
    uint8_t field_1F;
};
using Rdata_008A4518 = char[20];
struct __attribute__((packed)) Rdata_008A452C {
    char field_00[61];
    uint8_t unk_3D[2];
    uint8_t field_3F;
};
using Rdata_008A4594 = char[12];
struct __attribute__((packed)) Rdata_008A45A0 {
    char field_00[7];
    uint8_t unk_07[1];
    uint8_t unk_08[3];
    uint8_t field_0B;
};
using Rdata_008A45AC = char[56];
struct __attribute__((packed)) Rdata_008A45E4 {
    char field_00[55];
    uint8_t unk_37;
};
struct __attribute__((packed)) Rdata_008A461C {
    char field_00[6];
    uint8_t unk_06[1];
    uint8_t field_07;
};
struct __attribute__((packed)) Rdata_008A4624 {
    char field_00[42];
    uint8_t unk_2A;
    uint8_t field_2B;
};
using Rdata_008A4650 = char[24];
struct __attribute__((packed)) Rdata_008A4668 {
    char field_00[18];
    uint8_t unk_12[2];
};
struct __attribute__((packed)) Rdata_008A467C {
    char field_00[38];
    uint8_t unk_26[2];
};
struct __attribute__((packed)) Rdata_008A46A4 {
    char field_00[29];
    uint8_t unk_1D[2];
    uint8_t field_1F;
};
struct __attribute__((packed)) Rdata_008A46C4 {
    char field_00[15];
    uint8_t unk_0F;
};
struct __attribute__((packed)) Rdata_008A46D4 {
    char field_00[14];
    uint8_t unk_0E[1];
    uint8_t field_0F;
};
struct __attribute__((packed)) Rdata_008A46E4 {
    char field_00[8];
    uint8_t field_08;
    uint8_t unk_09[2];
    uint8_t field_0B;
};
struct __attribute__((packed)) Rdata_008A46F0 {
    char field_00[20];
    uint8_t field_14[4];
};
struct __attribute__((packed)) Rdata_008A4708 {
    char field_00[19];
    uint8_t unk_13;
    uint8_t unk_14;
    uint8_t unk_15[2];
    uint8_t field_17;
};
struct __attribute__((packed)) Rdata_008A4720 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008A4728 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008A4730 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008A4738 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008A4740 {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_008A4748 {
    char field_00[7];
    uint8_t field_07;
};
struct __attribute__((packed)) Rdata_008A4770 {
    char field_00[30];
    uint8_t unk_1E;
    uint8_t field_1F;
};
struct __attribute__((packed)) Rdata_008A4790 {
    char field_00[30];
    uint8_t unk_1E;
    uint8_t field_1F;
};
using Rdata_008A47B0 = char[20];
struct __attribute__((packed)) Rdata_008A47C4 {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_008A47D4 {
    char field_00[26];
    uint8_t unk_1A[2];
};
struct __attribute__((packed)) Rdata_008A481C {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008A4824 {
    char field_00[18];
    uint8_t unk_12[2];
};
using Rdata_008A4838 = char[16];
struct __attribute__((packed)) Rdata_008A4848 {
    char field_00[21];
    uint8_t unk_15[3];
};
struct __attribute__((packed)) Rdata_008A4860 {
    char field_00[21];
    uint8_t unk_15[3];
};
struct __attribute__((packed)) Rdata_008A4878 {
    char field_00[21];
    uint8_t unk_15[3];
};
struct __attribute__((packed)) Rdata_008A4890 {
    char field_00[22];
    uint8_t unk_16[2];
};
struct __attribute__((packed)) Rdata_008A48A8 {
    char field_00[23];
    uint8_t unk_17[1];
};
struct __attribute__((packed)) Rdata_008A48C0 {
    char field_00[23];
    uint8_t unk_17[1];
};
struct __attribute__((packed)) Rdata_008A48D8 {
    char field_00[23];
    uint8_t unk_17[1];
};
struct __attribute__((packed)) Rdata_008A48F0 {
    char field_00[21];
    uint8_t unk_15[3];
};
struct __attribute__((packed)) Rdata_008A4908 {
    char field_00[22];
    uint8_t unk_16[2];
};
struct __attribute__((packed)) Rdata_008A4920 {
    char field_00[22];
    uint8_t unk_16[2];
};
struct __attribute__((packed)) Rdata_008A4938 {
    char field_00[22];
    uint8_t unk_16[2];
};
struct __attribute__((packed)) Rdata_008A4950 {
    char field_00[23];
    uint8_t unk_17[1];
};
struct __attribute__((packed)) Rdata_008A4968 {
    char field_00[22];
    uint8_t unk_16[1];
    uint8_t field_17;
};
struct __attribute__((packed)) Rdata_008A4980 {
    char field_00[17];
    uint8_t unk_11[2];
    uint8_t field_13;
};
struct __attribute__((packed)) Rdata_008A4994 {
    char field_00[25];
    uint8_t unk_19[2];
    uint8_t field_1B;
};
struct __attribute__((packed)) Rdata_008A49B0 {
    char field_00[25];
    uint8_t unk_19[2];
    uint8_t field_1B;
};
struct __attribute__((packed)) Rdata_008A49CC {
    char field_00[26];
    uint8_t unk_1A[1];
    uint8_t field_1B;
};
struct __attribute__((packed)) Rdata_008A49E8 {
    char field_00[13];
    uint8_t unk_0D[2];
    uint8_t field_0F;
};
struct __attribute__((packed)) Rdata_008A49F8 {
    char field_00[15];
    uint8_t field_0F;
};
struct __attribute__((packed)) Rdata_008A4A08 {
    char field_00[14];
    uint8_t unk_0E[1];
    uint8_t field_0F;
};
struct __attribute__((packed)) Rdata_008A4A18 {
    char field_00[13];
    uint8_t unk_0D[2];
    uint8_t field_0F;
};
using Rdata_008A4A28 = char[12];
using Rdata_008A4A34 = char[20];
struct __attribute__((packed)) Rdata_008A4A48 {
    char field_00[17];
    uint8_t unk_11[2];
    uint8_t field_13;
};
struct __attribute__((packed)) Rdata_008A4A5C {
    char field_00[17];
    uint8_t unk_11[2];
    uint8_t field_13;
};
struct __attribute__((packed)) Rdata_008A4A70 {
    char field_00[13];
    uint8_t unk_0D[2];
    uint8_t field_0F;
};
struct __attribute__((packed)) Rdata_008A4A80 {
    char field_00[15];
    uint8_t field_0F;
};
struct __attribute__((packed)) Rdata_008A4A90 {
    char field_00[5];
    uint8_t unk_05[2];
    uint8_t field_07;
};
using Rdata_008A4A98 = char[16];
using Rdata_008A4AA8 = char[16];
struct __attribute__((packed)) Rdata_008A4AB8 {
    char field_00[23];
    uint8_t field_17;
};
struct __attribute__((packed)) Rdata_008A4AD0 {
    char field_00[7];
    uint8_t field_07;
};
struct __attribute__((packed)) Rdata_008A4AD8 {
    char field_00[17];
    uint8_t unk_11[2];
    uint8_t field_13;
};
using Rdata_008A4AEC = char[8];
struct __attribute__((packed)) Rdata_008A4AF4 {
    char field_00[10];
    uint8_t unk_0A[1];
    uint8_t field_0B;
};
struct __attribute__((packed)) Rdata_008A4B00 {
    char field_00[9];
    uint8_t unk_09[2];
    uint8_t field_0B;
};
struct __attribute__((packed)) Rdata_008A4B0C {
    char field_00[9];
    uint8_t unk_09[2];
    uint8_t field_0B;
};
using Rdata_008A4B18 = char[16];
using Rdata_008A4B28 = char[12];
struct __attribute__((packed)) Rdata_008A4B34 {
    char field_00[13];
    uint8_t unk_0D[2];
    uint8_t field_0F;
};
struct __attribute__((packed)) Rdata_008A4B44 {
    char field_00[18];
    uint8_t unk_12[1];
    uint8_t field_13;
};
using Rdata_008A4B58 = char[16];
struct __attribute__((packed)) Rdata_008A4B68 {
    char field_00[14];
    uint8_t unk_0E[1];
    uint8_t field_0F;
};
struct __attribute__((packed)) Rdata_008A4B78 {
    char field_00[23];
    uint8_t field_17;
};
struct __attribute__((packed)) Rdata_008A4B90 {
    char field_00[18];
    uint8_t unk_12[1];
    uint8_t field_13;
};
using Rdata_008A4BA4 = char[16];
using Rdata_008A4BB4 = char[12];
struct __attribute__((packed)) Rdata_008A4BC0 {
    char field_00[18];
    uint8_t unk_12[1];
    uint8_t field_13;
};
struct __attribute__((packed)) Rdata_008A4BD4 {
    char field_00[15];
    uint8_t field_0F;
};
struct __attribute__((packed)) Rdata_008A4BE4 {
    char field_00[17];
    uint8_t unk_11[2];
    uint8_t field_13;
};
struct __attribute__((packed)) Rdata_008A4BF8 {
    char field_00[13];
    uint8_t unk_0D[2];
    uint8_t field_0F;
};
struct __attribute__((packed)) Rdata_008A4C08 {
    char field_00[11];
    uint8_t field_0B;
};
struct __attribute__((packed)) Rdata_008A4C14 {
    char field_00[21];
    uint8_t unk_15[2];
    uint8_t field_17;
};
struct __attribute__((packed)) Rdata_008A4C2C {
    char field_00[14];
    uint8_t unk_0E[1];
    uint8_t field_0F;
};
struct __attribute__((packed)) Rdata_008A4C3C {
    char field_00[17];
    uint8_t unk_11[2];
    uint8_t field_13;
};
struct __attribute__((packed)) Rdata_008A4C50 {
    char field_00[18];
    uint8_t unk_12[1];
    uint8_t field_13;
};
struct __attribute__((packed)) Rdata_008A4C64 {
    char field_00[23];
    uint8_t field_17;
};
struct __attribute__((packed)) Rdata_008A4C7C {
    char field_00[9];
    uint8_t unk_09[2];
    uint8_t field_0B;
};
using Rdata_008A4C88 = char[12];
struct __attribute__((packed)) Rdata_008A4C94 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_008A4CA0 {
    char field_00[9];
    uint8_t unk_09[2];
    uint8_t field_0B;
};
struct __attribute__((packed)) Rdata_008A4CAC {
    char field_00[10];
    uint8_t unk_0A[1];
    uint8_t field_0B;
};
struct __attribute__((packed)) Rdata_008A4CB8 {
    char field_00[15];
    uint8_t field_0F;
};
struct __attribute__((packed)) Rdata_008A4CC8 {
    char field_00[21];
    uint8_t unk_15[2];
    uint8_t field_17;
};
struct __attribute__((packed)) Rdata_008A4CE0 {
    char field_00[15];
    uint8_t field_0F;
};
struct __attribute__((packed)) Rdata_008A4CF0 {
    char field_00[18];
    uint8_t unk_12[1];
    uint8_t field_13;
};
struct __attribute__((packed)) Rdata_008A4D04 {
    char field_00[13];
    uint8_t unk_0D[2];
    uint8_t field_0F;
};
using Rdata_008A4D14 = char[16];
using Rdata_008A4D24 = char[20];
struct __attribute__((packed)) Rdata_008A4D38 {
    char field_00[14];
    uint8_t unk_0E[1];
    uint8_t field_0F;
};
struct __attribute__((packed)) Rdata_008A4D48 {
    char field_00[10];
    uint8_t unk_0A[1];
    uint8_t field_0B;
};
struct __attribute__((packed)) Rdata_008A4D54 {
    char field_00[13];
    uint8_t unk_0D[2];
    uint8_t field_0F;
};
struct __attribute__((packed)) Rdata_008A4D64 {
    char field_00[15];
    uint8_t field_0F;
};
using Rdata_008A4D74 = char[16];
struct __attribute__((packed)) Rdata_008A4D84 {
    char field_00[14];
    uint8_t unk_0E[1];
    uint8_t field_0F;
};
struct __attribute__((packed)) Rdata_008A4D94 {
    char field_00[13];
    uint8_t unk_0D[2];
    uint8_t field_0F;
};
struct __attribute__((packed)) Rdata_008A4DA4 {
    char field_00[19];
    uint8_t field_13;
};
struct __attribute__((packed)) Rdata_008A4DB8 {
    char field_00[13];
    uint8_t unk_0D[2];
    uint8_t field_0F;
};
struct __attribute__((packed)) Rdata_008A4DC8 {
    char field_00[18];
    uint8_t unk_12[1];
    uint8_t field_13;
};
struct __attribute__((packed)) Rdata_008A4DDC {
    char field_00[17];
    uint8_t unk_11[2];
    uint8_t field_13;
};
using Rdata_008A4DF0 = char[16];
struct __attribute__((packed)) Rdata_008A4E00 {
    char field_00[14];
    uint8_t unk_0E[1];
    uint8_t field_0F;
};
struct __attribute__((packed)) Rdata_008A4E10 {
    char field_00[11];
    uint8_t field_0B;
};
struct __attribute__((packed)) Rdata_008A4E1C {
    char field_00[17];
    uint8_t unk_11[2];
    uint8_t field_13;
};
struct __attribute__((packed)) Rdata_008A4E30 {
    char field_00[18];
    uint8_t unk_12[1];
    uint8_t field_13;
};
struct __attribute__((packed)) Rdata_008A4E44 {
    char field_00[22];
    uint8_t unk_16[1];
    uint8_t field_17;
};
using Rdata_008A4E5C = char[24];
using Rdata_008A4E74 = char[16];
using Rdata_008A4E84 = char[16];
using Rdata_008A4E94 = char[20];
using Rdata_008A4EA8 = char[20];
struct __attribute__((packed)) Rdata_008A4EBC {
    char field_00[11];
    uint8_t field_0B;
};
struct __attribute__((packed)) Rdata_008A4EC8 {
    char field_00[19];
    uint8_t field_13;
};
using Rdata_008A4EDC = char[12];
struct __attribute__((packed)) Rdata_008A4EE8 {
    char field_00[10];
    uint8_t unk_0A[1];
    uint8_t field_0B;
};
struct __attribute__((packed)) Rdata_008A4EF4 {
    char field_00[14];
    uint8_t unk_0E[1];
    uint8_t field_0F;
};
struct __attribute__((packed)) Rdata_008A4F04 {
    char field_00[14];
    uint8_t unk_0E[1];
    uint8_t field_0F;
};
struct __attribute__((packed)) Rdata_008A4F14 {
    char field_00[10];
    uint8_t unk_0A[1];
    uint8_t field_0B;
};
struct __attribute__((packed)) Rdata_008A4F20 {
    char field_00[22];
    uint8_t unk_16[1];
    uint8_t field_17;
};
struct __attribute__((packed)) Rdata_008A4F38 {
    char field_00[17];
    uint8_t unk_11[2];
    uint8_t field_13;
};
struct __attribute__((packed)) Rdata_008A4F4C {
    char field_00[15];
    uint8_t field_0F;
};
struct __attribute__((packed)) Rdata_008A4F5C {
    char field_00[9];
    uint8_t unk_09[2];
    uint8_t field_0B;
};
using Rdata_008A4F68 = char[16];
using Rdata_008A4F78 = char[20];
using Rdata_008A4F8C = char[20];
struct __attribute__((packed)) Rdata_008A4FA0 {
    char field_00[13];
    uint8_t unk_0D[2];
    uint8_t field_0F;
};
struct __attribute__((packed)) Rdata_008A4FB0 {
    char field_00[14];
    uint8_t unk_0E[1];
    uint8_t field_0F;
};
struct __attribute__((packed)) Rdata_008A4FC0 {
    char field_00[21];
    uint8_t unk_15[2];
    uint8_t field_17;
};
struct __attribute__((packed)) Rdata_008A4FD8 {
    char field_00[22];
    uint8_t unk_16[1];
    uint8_t field_17;
};
struct __attribute__((packed)) Rdata_008A4FF0 {
    char field_00[18];
    uint8_t unk_12[1];
    uint8_t field_13;
};
using Rdata_008A5004 = char[20];
struct __attribute__((packed)) Rdata_008A5018 {
    char field_00[15];
    uint8_t field_0F;
};
struct __attribute__((packed)) Rdata_008A5028 {
    char field_00[25];
    uint8_t unk_19[2];
    uint8_t field_1B;
};
struct __attribute__((packed)) Rdata_008A5044 {
    char field_00[18];
    uint8_t unk_12[1];
    uint8_t field_13;
};
struct __attribute__((packed)) Rdata_008A5058 {
    char field_00[22];
    uint8_t unk_16[1];
    uint8_t field_17;
};
struct __attribute__((packed)) Rdata_008A5070 {
    char field_00[19];
    uint8_t field_13;
};
using Rdata_008A5084 = char[16];
struct __attribute__((packed)) Rdata_008A5094 {
    char field_00[10];
    uint8_t unk_0A[1];
    uint8_t field_0B;
};
using Rdata_008A50A0 = char[16];
struct __attribute__((packed)) Rdata_008A50B0 {
    char field_00[19];
    uint8_t field_13;
};
struct __attribute__((packed)) Rdata_008A50C4 {
    char field_00[18];
    uint8_t unk_12[1];
    uint8_t field_13;
};
using Rdata_008A50D8 = char[24];
struct __attribute__((packed)) Rdata_008A50F0 {
    char field_00[25];
    uint8_t unk_19[2];
    uint8_t field_1B;
};
using Rdata_008A510C = char[20];
struct __attribute__((packed)) Rdata_008A5120 {
    char field_00[11];
    uint8_t field_0B;
};
struct __attribute__((packed)) Rdata_008A512C {
    char field_00[14];
    uint8_t unk_0E[1];
    uint8_t field_0F;
};
struct __attribute__((packed)) Rdata_008A513C {
    char field_00[17];
    uint8_t unk_11[2];
    uint8_t field_13;
};
struct __attribute__((packed)) Rdata_008A5150 {
    char field_00[13];
    uint8_t unk_0D[2];
    uint8_t field_0F;
};
struct __attribute__((packed)) Rdata_008A5160 {
    char field_00[23];
    uint8_t field_17;
};
struct __attribute__((packed)) Rdata_008A5178 {
    char field_00[13];
    uint8_t unk_0D[2];
    uint8_t field_0F;
};
using Rdata_008A5188 = char[20];
struct __attribute__((packed)) Rdata_008A519C {
    char field_00[11];
    uint8_t field_0B;
};
struct __attribute__((packed)) Rdata_008A51A8 {
    char field_00[15];
    uint8_t field_0F;
};
struct __attribute__((packed)) Rdata_008A51B8 {
    char field_00[15];
    uint8_t field_0F;
};
struct __attribute__((packed)) Rdata_008A51C8 {
    char field_00[18];
    uint8_t unk_12[1];
    uint8_t field_13;
};
struct __attribute__((packed)) Rdata_008A51DC {
    char field_00[22];
    uint8_t unk_16[1];
    uint8_t field_17;
};
struct __attribute__((packed)) Rdata_008A51F4 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_008A5200 {
    char field_00[5];
    uint8_t unk_05[2];
    uint8_t field_07;
};
struct __attribute__((packed)) Rdata_008A5208 {
    char field_00[15];
    uint8_t field_0F;
};
struct __attribute__((packed)) Rdata_008A5218 {
    char field_00[18];
    uint8_t unk_12[2];
    uint8_t unk_14[3];
    uint8_t field_17;
};
using Rdata_008A5230 = char[12];
struct __attribute__((packed)) Rdata_008A523C {
    char field_00[21];
    uint8_t unk_15[3];
};
struct __attribute__((packed)) Rdata_008A5254 {
    char field_00[5];
    uint8_t unk_05[2];
    uint8_t field_07;
};
struct __attribute__((packed)) Rdata_008A525C {
    char field_00[21];
    uint8_t unk_15[2];
    uint8_t field_17;
};
struct __attribute__((packed)) Rdata_008A5274 {
    char field_00[18];
    uint8_t unk_12[1];
    uint8_t field_13;
};
struct __attribute__((packed)) Rdata_008A5288 {
    char field_00[14];
    uint8_t unk_0E[1];
    uint8_t field_0F;
};
struct __attribute__((packed)) Rdata_008A5298 {
    char field_00[6];
    uint8_t unk_06[1];
    uint8_t field_07;
};
struct __attribute__((packed)) Rdata_008A52A0 {
    char field_00[14];
    uint8_t unk_0E[2];
    uint8_t unk_10[3];
    uint8_t field_13;
};
struct __attribute__((packed)) Rdata_008A52B4 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008A52BC {
    char field_00[7];
    uint8_t field_07;
};
struct __attribute__((packed)) Rdata_008A52C4 {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_008A52D8 {
    char field_00[5];
    uint8_t unk_05[2];
    uint8_t field_07;
};
struct __attribute__((packed)) Rdata_008A52E0 {
    char field_00[10];
    uint8_t unk_0A[1];
    uint8_t field_0B;
};
struct __attribute__((packed)) Rdata_008A52EC {
    char field_00[15];
    uint8_t unk_0F[1];
    uint8_t unk_10[3];
    uint8_t field_13;
};
struct __attribute__((packed)) Rdata_008A5300 {
    char field_00[23];
    uint8_t unk_17[1];
};
using Rdata_008A5318 = char[8];
struct __attribute__((packed)) Rdata_008A5320 {
    char field_00[15];
    uint8_t field_0F;
};
struct __attribute__((packed)) Rdata_008A5330 {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_008A5344 {
    char field_00[6];
    uint8_t unk_06[1];
    uint8_t field_07;
};
using Rdata_008A534C = char[8];
using Rdata_008A5354 = char[8];
struct __attribute__((packed)) Rdata_008A536C {
    char field_00[6];
    uint8_t unk_06[1];
    uint8_t field_07;
};
struct __attribute__((packed)) Rdata_008A5374 {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_008A6774 {
    char field_00[13];
    uint8_t unk_0D[2];
    uint8_t field_0F;
};
struct __attribute__((packed)) Rdata_008A6784 {
    char field_00[9];
    uint8_t unk_09[2];
    uint8_t field_0B;
};
struct __attribute__((packed)) Rdata_008A6790 {
    char field_00[6];
    uint8_t unk_06[1];
    uint8_t field_07;
};
struct __attribute__((packed)) Rdata_008A6798 {
    char field_00[9];
    uint8_t unk_09[3];
};
using Rdata_008A67EC = char[8];
struct __attribute__((packed)) Rdata_008A67F4 {
    char field_00[5];
    uint8_t unk_05[2];
    uint8_t field_07;
};
struct __attribute__((packed)) Rdata_008A68AC {
    char field_00[7];
    uint8_t field_07;
};
struct __attribute__((packed)) Rdata_008A68B4 {
    char field_00[9];
    uint8_t unk_09[2];
    uint8_t field_0B;
};
struct __attribute__((packed)) Rdata_008A6D44 {
    char field_00[9];
    uint8_t unk_09[2];
    uint8_t field_0B;
};
struct __attribute__((packed)) Rdata_008A6D50 {
    char field_00[13];
    uint8_t unk_0D[2];
    uint8_t field_0F;
};
struct __attribute__((packed)) Rdata_008A6E3C {
    char field_00[10];
    uint8_t unk_0A[1];
    uint8_t field_0B;
};
struct __attribute__((packed)) Rdata_008A6E48 {
    char field_00[9];
    uint8_t unk_09[2];
    uint8_t field_0B;
};
struct __attribute__((packed)) Rdata_008A7744 {
    char field_00[7];
    uint8_t field_07;
};
using Rdata_008A774C = char[12];
struct __attribute__((packed)) Rdata_008A7758 {
    char field_00[10];
    uint8_t unk_0A[1];
    uint8_t field_0B;
};
struct __attribute__((packed)) Rdata_008A7764 {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_008A7790 {
    char field_00[13];
    uint8_t unk_0D[2];
    uint8_t field_0F;
};
struct __attribute__((packed)) Rdata_008A77A0 {
    char field_00[14];
    uint8_t unk_0E[1];
    uint8_t field_0F;
};
struct __attribute__((packed)) Rdata_008A77F8 {
    char field_00[7];
    uint8_t field_07;
};
struct __attribute__((packed)) Rdata_008A7838 {
    char field_00[13];
    uint8_t unk_0D[2];
    uint8_t field_0F;
};
struct __attribute__((packed)) Rdata_008A7848 {
    char field_00[14];
    uint8_t unk_0E[1];
    uint8_t field_0F;
};
struct __attribute__((packed)) Rdata_008A7858 {
    char field_00[14];
    uint8_t unk_0E[1];
    uint8_t field_0F;
};
using Rdata_008A7868 = char[12];
struct __attribute__((packed)) Rdata_008A78AC {
    char field_00[29];
    uint8_t unk_1D[2];
    uint8_t field_1F;
};
struct __attribute__((packed)) Rdata_008A78E8 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_008A7918 {
    char field_00[11];
    uint8_t field_0B;
};
struct __attribute__((packed)) Rdata_008A7924 {
    char field_00[5];
    uint8_t unk_05[2];
    uint8_t field_07;
};
using Rdata_008A792C = char[12];
struct __attribute__((packed)) Rdata_008A7944 {
    char field_00[10];
    uint8_t unk_0A[1];
    uint8_t field_0B;
};
struct __attribute__((packed)) Rdata_008A7950 {
    char field_00[10];
    uint8_t unk_0A[1];
    uint8_t field_0B;
};
using Rdata_008A795C = char[12];
struct __attribute__((packed)) Rdata_008A7968 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_008A7CB8 {
    char field_00[10];
    uint8_t unk_0A[1];
    uint8_t field_0B;
};
struct __attribute__((packed)) Rdata_008A7CC4 {
    char field_00[14];
    uint8_t unk_0E[1];
    uint8_t field_0F;
};
using Rdata_008A7CD4 = char[12];
using Rdata_008A7D04 = char[8];
struct __attribute__((packed)) Rdata_008AE914 {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_008B8188 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008B8190 {
    char field_00[7];
    uint8_t unk_07[1];
    uint32_t unk_08;
};
struct __attribute__((packed)) Rdata_008B819C {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Group_008D8F9C {
    uint8_t removed_00[8];  // с 0x008D8F9C: снято 2440 байт (removed.txt)
};
extern NFS_COPY_READONLY Rdata_00894938 rdata_00894938 __asm__("rdata_00894938");
extern NFS_COPY_READONLY Rdata_00897730 rdata_00897730 __asm__("rdata_00897730");
extern NFS_COPY_READONLY Rdata_0089E520 rdata_0089E520 __asm__("rdata_0089E520");
extern NFS_COPY_READONLY Rdata_008A3A70 rdata_008A3A70 __asm__("rdata_008A3A70");
extern NFS_COPY_READONLY Rdata_008A3C00 rdata_008A3C00 __asm__("rdata_008A3C00");
extern NFS_COPY_READONLY Rdata_008A3C64 rdata_008A3C64 __asm__("rdata_008A3C64");
extern NFS_COPY_READONLY Rdata_008A3CAC rdata_008A3CAC __asm__("rdata_008A3CAC");
extern NFS_COPY_READONLY Rdata_008A3CB4 rdata_008A3CB4 __asm__("rdata_008A3CB4");
extern NFS_COPY_READONLY Rdata_008A3CC0 rdata_008A3CC0 __asm__("rdata_008A3CC0");
extern NFS_COPY_READONLY Rdata_008A3CC8 rdata_008A3CC8 __asm__("rdata_008A3CC8");
extern NFS_COPY_READONLY Rdata_008A3CD0 rdata_008A3CD0 __asm__("rdata_008A3CD0");
extern NFS_COPY_READONLY Rdata_008A3CD8 rdata_008A3CD8 __asm__("rdata_008A3CD8");
extern NFS_COPY_READONLY Rdata_008A3CE4 rdata_008A3CE4 __asm__("rdata_008A3CE4");
extern NFS_COPY_READONLY Rdata_008A3CF4 rdata_008A3CF4 __asm__("rdata_008A3CF4");
extern NFS_COPY_READONLY Rdata_008A3D00 rdata_008A3D00 __asm__("rdata_008A3D00");
extern NFS_COPY_READONLY Rdata_008A3D08 rdata_008A3D08 __asm__("rdata_008A3D08");
extern NFS_COPY_READONLY Rdata_008A3D10 rdata_008A3D10 __asm__("rdata_008A3D10");
extern NFS_COPY_READONLY Rdata_008A3D18 rdata_008A3D18 __asm__("rdata_008A3D18");
extern NFS_COPY_READONLY Rdata_008A3D24 rdata_008A3D24 __asm__("rdata_008A3D24");
extern NFS_COPY_READONLY Rdata_008A3EBC rdata_008A3EBC __asm__("rdata_008A3EBC");
extern NFS_COPY_READONLY Rdata_008A3EC8 rdata_008A3EC8 __asm__("rdata_008A3EC8");
extern NFS_COPY_READONLY Rdata_008A3ED8 rdata_008A3ED8 __asm__("rdata_008A3ED8");
extern NFS_COPY_READONLY Rdata_008A3EF8 rdata_008A3EF8 __asm__("rdata_008A3EF8");
extern NFS_COPY_READONLY Rdata_008A3F1C rdata_008A3F1C __asm__("rdata_008A3F1C");
extern NFS_COPY_READONLY Rdata_008A3F2C rdata_008A3F2C __asm__("rdata_008A3F2C");
extern NFS_COPY_READONLY Rdata_008A3F34 rdata_008A3F34 __asm__("rdata_008A3F34");
extern NFS_COPY_READONLY Rdata_008A3F3C rdata_008A3F3C __asm__("rdata_008A3F3C");
extern NFS_COPY_READONLY Rdata_008A3F44 rdata_008A3F44 __asm__("rdata_008A3F44");
extern NFS_COPY_READONLY Rdata_008A3F50 rdata_008A3F50 __asm__("rdata_008A3F50");
extern NFS_COPY_READONLY Rdata_008A3F58 rdata_008A3F58 __asm__("rdata_008A3F58");
extern NFS_COPY_READONLY Rdata_008A3F60 rdata_008A3F60 __asm__("rdata_008A3F60");
extern NFS_COPY_READONLY Rdata_008A3F68 rdata_008A3F68 __asm__("rdata_008A3F68");
extern NFS_COPY_READONLY Rdata_008A3F74 rdata_008A3F74 __asm__("rdata_008A3F74");
extern NFS_COPY_READONLY Rdata_008A3F80 rdata_008A3F80 __asm__("rdata_008A3F80");
extern NFS_COPY_READONLY Rdata_008A3F8C rdata_008A3F8C __asm__("rdata_008A3F8C");
extern NFS_COPY_READONLY Rdata_008A3F98 rdata_008A3F98 __asm__("rdata_008A3F98");
extern NFS_COPY_READONLY Rdata_008A3FA0 rdata_008A3FA0 __asm__("rdata_008A3FA0");
extern NFS_COPY_READONLY Rdata_008A3FA8 rdata_008A3FA8 __asm__("rdata_008A3FA8");
extern NFS_COPY_READONLY Rdata_008A3FC0 rdata_008A3FC0 __asm__("rdata_008A3FC0");
extern NFS_COPY_READONLY Rdata_008A3FC7 rdata_008A3FC7 __asm__("rdata_008A3FC7");
extern NFS_COPY_READONLY uint16_t rdata_008A40C8 __asm__("rdata_008A40C8");
extern NFS_COPY_READONLY Rdata_008A40CA rdata_008A40CA __asm__("rdata_008A40CA");
extern NFS_COPY_READONLY Rdata_008A40CC rdata_008A40CC __asm__("rdata_008A40CC");
extern NFS_COPY_READONLY uint32_t rdata_008A40D8 __asm__("rdata_008A40D8");
extern NFS_COPY_READONLY Rdata_008A40DC rdata_008A40DC __asm__("rdata_008A40DC");
extern NFS_COPY_READONLY Rdata_008A40EC rdata_008A40EC __asm__("rdata_008A40EC");
extern NFS_COPY_READONLY Rdata_008A4100 rdata_008A4100 __asm__("rdata_008A4100");
extern NFS_COPY_READONLY Rdata_008A4114 rdata_008A4114 __asm__("rdata_008A4114");
extern NFS_COPY_READONLY Rdata_008A412C rdata_008A412C __asm__("rdata_008A412C");
extern NFS_COPY_READONLY Rdata_008A4138 rdata_008A4138 __asm__("rdata_008A4138");
extern NFS_COPY_READONLY Rdata_008A4158 rdata_008A4158 __asm__("rdata_008A4158");
extern NFS_COPY_READONLY Rdata_008A4160 rdata_008A4160 __asm__("rdata_008A4160");
extern NFS_COPY_READONLY Rdata_008A4168 rdata_008A4168 __asm__("rdata_008A4168");
extern NFS_COPY_READONLY Rdata_008A4178 rdata_008A4178 __asm__("rdata_008A4178");
extern NFS_COPY_READONLY Rdata_008A4180 rdata_008A4180 __asm__("rdata_008A4180");
extern NFS_COPY_READONLY Rdata_008A4188 rdata_008A4188 __asm__("rdata_008A4188");
extern NFS_COPY_READONLY Rdata_008A4190 rdata_008A4190 __asm__("rdata_008A4190");
extern NFS_COPY_READONLY Rdata_008A4198 rdata_008A4198 __asm__("rdata_008A4198");
extern NFS_COPY_READONLY Rdata_008A41BC rdata_008A41BC __asm__("rdata_008A41BC");
extern NFS_COPY_READONLY Rdata_008A41D8 rdata_008A41D8 __asm__("rdata_008A41D8");
extern NFS_COPY_READONLY Rdata_008A41E4 rdata_008A41E4 __asm__("rdata_008A41E4");
extern NFS_COPY_READONLY Rdata_008A41FC rdata_008A41FC __asm__("rdata_008A41FC");
extern NFS_COPY_READONLY Rdata_008A420C rdata_008A420C __asm__("rdata_008A420C");
extern NFS_COPY_READONLY Rdata_008A4214 rdata_008A4214 __asm__("rdata_008A4214");
extern NFS_COPY_READONLY Rdata_008A4228 rdata_008A4228 __asm__("rdata_008A4228");
extern NFS_COPY_READONLY Rdata_008A423C rdata_008A423C __asm__("rdata_008A423C");
extern NFS_COPY_READONLY Rdata_008A4268 rdata_008A4268 __asm__("rdata_008A4268");
extern NFS_COPY_READONLY Rdata_008A4274 rdata_008A4274 __asm__("rdata_008A4274");
extern NFS_COPY_READONLY Rdata_008A427C rdata_008A427C __asm__("rdata_008A427C");
extern NFS_COPY_READONLY Rdata_008A4298 rdata_008A4298 __asm__("rdata_008A4298");
extern NFS_COPY_READONLY Rdata_008A42B8 rdata_008A42B8 __asm__("rdata_008A42B8");
extern NFS_COPY_READONLY Rdata_008A42E0 rdata_008A42E0 __asm__("rdata_008A42E0");
extern NFS_COPY_READONLY Rdata_008A42F4 rdata_008A42F4 __asm__("rdata_008A42F4");
extern NFS_COPY_READONLY Rdata_008A4314 rdata_008A4314 __asm__("rdata_008A4314");
extern NFS_COPY_READONLY Rdata_008A4328 rdata_008A4328 __asm__("rdata_008A4328");
extern NFS_COPY_READONLY Rdata_008A4340 rdata_008A4340 __asm__("rdata_008A4340");
extern NFS_COPY_READONLY Rdata_008A434C rdata_008A434C __asm__("rdata_008A434C");
extern NFS_COPY_READONLY Rdata_008A4368 rdata_008A4368 __asm__("rdata_008A4368");
extern NFS_COPY_READONLY Rdata_008A439C rdata_008A439C __asm__("rdata_008A439C");
extern NFS_COPY_READONLY Rdata_008A43C4 rdata_008A43C4 __asm__("rdata_008A43C4");
extern NFS_COPY_READONLY Rdata_008A43DC rdata_008A43DC __asm__("rdata_008A43DC");
extern NFS_COPY_READONLY Rdata_008A43E4 rdata_008A43E4 __asm__("rdata_008A43E4");
extern NFS_COPY_READONLY Rdata_008A43F0 rdata_008A43F0 __asm__("rdata_008A43F0");
extern NFS_COPY_READONLY Rdata_008A43F8 rdata_008A43F8 __asm__("rdata_008A43F8");
extern NFS_COPY_READONLY Rdata_008A4400 rdata_008A4400 __asm__("rdata_008A4400");
extern NFS_COPY_READONLY Rdata_008A4408 rdata_008A4408 __asm__("rdata_008A4408");
extern NFS_COPY_READONLY Rdata_008A4410 rdata_008A4410 __asm__("rdata_008A4410");
extern NFS_COPY_READONLY Rdata_008A4418 rdata_008A4418 __asm__("rdata_008A4418");
extern NFS_COPY_READONLY Rdata_008A4420 rdata_008A4420 __asm__("rdata_008A4420");
extern NFS_COPY_READONLY Rdata_008A4428 rdata_008A4428 __asm__("rdata_008A4428");
extern NFS_COPY_READONLY Rdata_008A4430 rdata_008A4430 __asm__("rdata_008A4430");
extern NFS_COPY_READONLY Rdata_008A4438 rdata_008A4438 __asm__("rdata_008A4438");
extern NFS_COPY_READONLY Rdata_008A4440 rdata_008A4440 __asm__("rdata_008A4440");
extern NFS_COPY_READONLY Rdata_008A4448 rdata_008A4448 __asm__("rdata_008A4448");
extern NFS_COPY_READONLY Rdata_008A4454 rdata_008A4454 __asm__("rdata_008A4454");
extern NFS_COPY_READONLY Rdata_008A4498 rdata_008A4498 __asm__("rdata_008A4498");
extern NFS_COPY_READONLY Rdata_008A44B8 rdata_008A44B8 __asm__("rdata_008A44B8");
extern NFS_COPY_READONLY Rdata_008A44CC rdata_008A44CC __asm__("rdata_008A44CC");
extern NFS_COPY_READONLY Rdata_008A44F8 rdata_008A44F8 __asm__("rdata_008A44F8");
extern NFS_COPY_READONLY Rdata_008A4518 rdata_008A4518 __asm__("rdata_008A4518");
extern NFS_COPY_READONLY Rdata_008A452C rdata_008A452C __asm__("rdata_008A452C");
extern NFS_COPY_READONLY Rdata_008A4594 rdata_008A4594 __asm__("rdata_008A4594");
extern NFS_COPY_READONLY Rdata_008A45A0 rdata_008A45A0 __asm__("rdata_008A45A0");
extern NFS_COPY_READONLY Rdata_008A45AC rdata_008A45AC __asm__("rdata_008A45AC");
extern NFS_COPY_READONLY Rdata_008A45E4 rdata_008A45E4 __asm__("rdata_008A45E4");
extern NFS_COPY_READONLY Rdata_008A461C rdata_008A461C __asm__("rdata_008A461C");
extern NFS_COPY_READONLY Rdata_008A4624 rdata_008A4624 __asm__("rdata_008A4624");
extern NFS_COPY_READONLY Rdata_008A4650 rdata_008A4650 __asm__("rdata_008A4650");
extern NFS_COPY_READONLY Rdata_008A4668 rdata_008A4668 __asm__("rdata_008A4668");
extern NFS_COPY_READONLY Rdata_008A467C rdata_008A467C __asm__("rdata_008A467C");
extern NFS_COPY_READONLY Rdata_008A46A4 rdata_008A46A4 __asm__("rdata_008A46A4");
extern NFS_COPY_READONLY Rdata_008A46C4 rdata_008A46C4 __asm__("rdata_008A46C4");
extern NFS_COPY_READONLY Rdata_008A46D4 rdata_008A46D4 __asm__("rdata_008A46D4");
extern NFS_COPY_READONLY Rdata_008A46E4 rdata_008A46E4 __asm__("rdata_008A46E4");
extern NFS_COPY_READONLY Rdata_008A46F0 rdata_008A46F0 __asm__("rdata_008A46F0");
extern NFS_COPY_READONLY Rdata_008A4708 rdata_008A4708 __asm__("rdata_008A4708");
extern NFS_COPY_READONLY Rdata_008A4720 rdata_008A4720 __asm__("rdata_008A4720");
extern NFS_COPY_READONLY Rdata_008A4728 rdata_008A4728 __asm__("rdata_008A4728");
extern NFS_COPY_READONLY Rdata_008A4730 rdata_008A4730 __asm__("rdata_008A4730");
extern NFS_COPY_READONLY Rdata_008A4738 rdata_008A4738 __asm__("rdata_008A4738");
extern NFS_COPY_READONLY Rdata_008A4740 rdata_008A4740 __asm__("rdata_008A4740");
extern NFS_COPY_READONLY Rdata_008A4748 rdata_008A4748 __asm__("rdata_008A4748");
extern NFS_COPY_READONLY Rdata_008A4770 rdata_008A4770 __asm__("rdata_008A4770");
extern NFS_COPY_READONLY Rdata_008A4790 rdata_008A4790 __asm__("rdata_008A4790");
extern NFS_COPY_READONLY Rdata_008A47B0 rdata_008A47B0 __asm__("rdata_008A47B0");
extern NFS_COPY_READONLY Rdata_008A47C4 rdata_008A47C4 __asm__("rdata_008A47C4");
extern NFS_COPY_READONLY Rdata_008A47D4 rdata_008A47D4 __asm__("rdata_008A47D4");
extern NFS_COPY_READONLY Rdata_008A481C rdata_008A481C __asm__("rdata_008A481C");
extern NFS_COPY_READONLY Rdata_008A4824 rdata_008A4824 __asm__("rdata_008A4824");
extern NFS_COPY_READONLY Rdata_008A4838 rdata_008A4838 __asm__("rdata_008A4838");
extern NFS_COPY_READONLY Rdata_008A4848 rdata_008A4848 __asm__("rdata_008A4848");
extern NFS_COPY_READONLY Rdata_008A4860 rdata_008A4860 __asm__("rdata_008A4860");
extern NFS_COPY_READONLY Rdata_008A4878 rdata_008A4878 __asm__("rdata_008A4878");
extern NFS_COPY_READONLY Rdata_008A4890 rdata_008A4890 __asm__("rdata_008A4890");
extern NFS_COPY_READONLY Rdata_008A48A8 rdata_008A48A8 __asm__("rdata_008A48A8");
extern NFS_COPY_READONLY Rdata_008A48C0 rdata_008A48C0 __asm__("rdata_008A48C0");
extern NFS_COPY_READONLY Rdata_008A48D8 rdata_008A48D8 __asm__("rdata_008A48D8");
extern NFS_COPY_READONLY Rdata_008A48F0 rdata_008A48F0 __asm__("rdata_008A48F0");
extern NFS_COPY_READONLY Rdata_008A4908 rdata_008A4908 __asm__("rdata_008A4908");
extern NFS_COPY_READONLY Rdata_008A4920 rdata_008A4920 __asm__("rdata_008A4920");
extern NFS_COPY_READONLY Rdata_008A4938 rdata_008A4938 __asm__("rdata_008A4938");
extern NFS_COPY_READONLY Rdata_008A4950 rdata_008A4950 __asm__("rdata_008A4950");
extern NFS_COPY_READONLY Rdata_008A4968 rdata_008A4968 __asm__("rdata_008A4968");
extern NFS_COPY_READONLY Rdata_008A4980 rdata_008A4980 __asm__("rdata_008A4980");
extern NFS_COPY_READONLY Rdata_008A4994 rdata_008A4994 __asm__("rdata_008A4994");
extern NFS_COPY_READONLY Rdata_008A49B0 rdata_008A49B0 __asm__("rdata_008A49B0");
extern NFS_COPY_READONLY Rdata_008A49CC rdata_008A49CC __asm__("rdata_008A49CC");
extern NFS_COPY_READONLY Rdata_008A49E8 rdata_008A49E8 __asm__("rdata_008A49E8");
extern NFS_COPY_READONLY Rdata_008A49F8 rdata_008A49F8 __asm__("rdata_008A49F8");
extern NFS_COPY_READONLY Rdata_008A4A08 rdata_008A4A08 __asm__("rdata_008A4A08");
extern NFS_COPY_READONLY Rdata_008A4A18 rdata_008A4A18 __asm__("rdata_008A4A18");
extern NFS_COPY_READONLY Rdata_008A4A28 rdata_008A4A28 __asm__("rdata_008A4A28");
extern NFS_COPY_READONLY Rdata_008A4A34 rdata_008A4A34 __asm__("rdata_008A4A34");
extern NFS_COPY_READONLY Rdata_008A4A48 rdata_008A4A48 __asm__("rdata_008A4A48");
extern NFS_COPY_READONLY Rdata_008A4A5C rdata_008A4A5C __asm__("rdata_008A4A5C");
extern NFS_COPY_READONLY Rdata_008A4A70 rdata_008A4A70 __asm__("rdata_008A4A70");
extern NFS_COPY_READONLY Rdata_008A4A80 rdata_008A4A80 __asm__("rdata_008A4A80");
extern NFS_COPY_READONLY Rdata_008A4A90 rdata_008A4A90 __asm__("rdata_008A4A90");
extern NFS_COPY_READONLY Rdata_008A4A98 rdata_008A4A98 __asm__("rdata_008A4A98");
extern NFS_COPY_READONLY Rdata_008A4AA8 rdata_008A4AA8 __asm__("rdata_008A4AA8");
extern NFS_COPY_READONLY Rdata_008A4AB8 rdata_008A4AB8 __asm__("rdata_008A4AB8");
extern NFS_COPY_READONLY Rdata_008A4AD0 rdata_008A4AD0 __asm__("rdata_008A4AD0");
extern NFS_COPY_READONLY Rdata_008A4AD8 rdata_008A4AD8 __asm__("rdata_008A4AD8");
extern NFS_COPY_READONLY Rdata_008A4AEC rdata_008A4AEC __asm__("rdata_008A4AEC");
extern NFS_COPY_READONLY Rdata_008A4AF4 rdata_008A4AF4 __asm__("rdata_008A4AF4");
extern NFS_COPY_READONLY Rdata_008A4B00 rdata_008A4B00 __asm__("rdata_008A4B00");
extern NFS_COPY_READONLY Rdata_008A4B0C rdata_008A4B0C __asm__("rdata_008A4B0C");
extern NFS_COPY_READONLY Rdata_008A4B18 rdata_008A4B18 __asm__("rdata_008A4B18");
extern NFS_COPY_READONLY Rdata_008A4B28 rdata_008A4B28 __asm__("rdata_008A4B28");
extern NFS_COPY_READONLY Rdata_008A4B34 rdata_008A4B34 __asm__("rdata_008A4B34");
extern NFS_COPY_READONLY Rdata_008A4B44 rdata_008A4B44 __asm__("rdata_008A4B44");
extern NFS_COPY_READONLY Rdata_008A4B58 rdata_008A4B58 __asm__("rdata_008A4B58");
extern NFS_COPY_READONLY Rdata_008A4B68 rdata_008A4B68 __asm__("rdata_008A4B68");
extern NFS_COPY_READONLY Rdata_008A4B78 rdata_008A4B78 __asm__("rdata_008A4B78");
extern NFS_COPY_READONLY Rdata_008A4B90 rdata_008A4B90 __asm__("rdata_008A4B90");
extern NFS_COPY_READONLY Rdata_008A4BA4 rdata_008A4BA4 __asm__("rdata_008A4BA4");
extern NFS_COPY_READONLY Rdata_008A4BB4 rdata_008A4BB4 __asm__("rdata_008A4BB4");
extern NFS_COPY_READONLY Rdata_008A4BC0 rdata_008A4BC0 __asm__("rdata_008A4BC0");
extern NFS_COPY_READONLY Rdata_008A4BD4 rdata_008A4BD4 __asm__("rdata_008A4BD4");
extern NFS_COPY_READONLY Rdata_008A4BE4 rdata_008A4BE4 __asm__("rdata_008A4BE4");
extern NFS_COPY_READONLY Rdata_008A4BF8 rdata_008A4BF8 __asm__("rdata_008A4BF8");
extern NFS_COPY_READONLY Rdata_008A4C08 rdata_008A4C08 __asm__("rdata_008A4C08");
extern NFS_COPY_READONLY Rdata_008A4C14 rdata_008A4C14 __asm__("rdata_008A4C14");
extern NFS_COPY_READONLY Rdata_008A4C2C rdata_008A4C2C __asm__("rdata_008A4C2C");
extern NFS_COPY_READONLY Rdata_008A4C3C rdata_008A4C3C __asm__("rdata_008A4C3C");
extern NFS_COPY_READONLY Rdata_008A4C50 rdata_008A4C50 __asm__("rdata_008A4C50");
extern NFS_COPY_READONLY Rdata_008A4C64 rdata_008A4C64 __asm__("rdata_008A4C64");
extern NFS_COPY_READONLY Rdata_008A4C7C rdata_008A4C7C __asm__("rdata_008A4C7C");
extern NFS_COPY_READONLY Rdata_008A4C88 rdata_008A4C88 __asm__("rdata_008A4C88");
extern NFS_COPY_READONLY Rdata_008A4C94 rdata_008A4C94 __asm__("rdata_008A4C94");
extern NFS_COPY_READONLY Rdata_008A4CA0 rdata_008A4CA0 __asm__("rdata_008A4CA0");
extern NFS_COPY_READONLY Rdata_008A4CAC rdata_008A4CAC __asm__("rdata_008A4CAC");
extern NFS_COPY_READONLY Rdata_008A4CB8 rdata_008A4CB8 __asm__("rdata_008A4CB8");
extern NFS_COPY_READONLY Rdata_008A4CC8 rdata_008A4CC8 __asm__("rdata_008A4CC8");
extern NFS_COPY_READONLY Rdata_008A4CE0 rdata_008A4CE0 __asm__("rdata_008A4CE0");
extern NFS_COPY_READONLY Rdata_008A4CF0 rdata_008A4CF0 __asm__("rdata_008A4CF0");
extern NFS_COPY_READONLY Rdata_008A4D04 rdata_008A4D04 __asm__("rdata_008A4D04");
extern NFS_COPY_READONLY Rdata_008A4D14 rdata_008A4D14 __asm__("rdata_008A4D14");
extern NFS_COPY_READONLY Rdata_008A4D24 rdata_008A4D24 __asm__("rdata_008A4D24");
extern NFS_COPY_READONLY Rdata_008A4D38 rdata_008A4D38 __asm__("rdata_008A4D38");
extern NFS_COPY_READONLY Rdata_008A4D48 rdata_008A4D48 __asm__("rdata_008A4D48");
extern NFS_COPY_READONLY Rdata_008A4D54 rdata_008A4D54 __asm__("rdata_008A4D54");
extern NFS_COPY_READONLY Rdata_008A4D64 rdata_008A4D64 __asm__("rdata_008A4D64");
extern NFS_COPY_READONLY Rdata_008A4D74 rdata_008A4D74 __asm__("rdata_008A4D74");
extern NFS_COPY_READONLY Rdata_008A4D84 rdata_008A4D84 __asm__("rdata_008A4D84");
extern NFS_COPY_READONLY Rdata_008A4D94 rdata_008A4D94 __asm__("rdata_008A4D94");
extern NFS_COPY_READONLY Rdata_008A4DA4 rdata_008A4DA4 __asm__("rdata_008A4DA4");
extern NFS_COPY_READONLY Rdata_008A4DB8 rdata_008A4DB8 __asm__("rdata_008A4DB8");
extern NFS_COPY_READONLY Rdata_008A4DC8 rdata_008A4DC8 __asm__("rdata_008A4DC8");
extern NFS_COPY_READONLY Rdata_008A4DDC rdata_008A4DDC __asm__("rdata_008A4DDC");
extern NFS_COPY_READONLY Rdata_008A4DF0 rdata_008A4DF0 __asm__("rdata_008A4DF0");
extern NFS_COPY_READONLY Rdata_008A4E00 rdata_008A4E00 __asm__("rdata_008A4E00");
extern NFS_COPY_READONLY Rdata_008A4E10 rdata_008A4E10 __asm__("rdata_008A4E10");
extern NFS_COPY_READONLY Rdata_008A4E1C rdata_008A4E1C __asm__("rdata_008A4E1C");
extern NFS_COPY_READONLY Rdata_008A4E30 rdata_008A4E30 __asm__("rdata_008A4E30");
extern NFS_COPY_READONLY Rdata_008A4E44 rdata_008A4E44 __asm__("rdata_008A4E44");
extern NFS_COPY_READONLY Rdata_008A4E5C rdata_008A4E5C __asm__("rdata_008A4E5C");
extern NFS_COPY_READONLY Rdata_008A4E74 rdata_008A4E74 __asm__("rdata_008A4E74");
extern NFS_COPY_READONLY Rdata_008A4E84 rdata_008A4E84 __asm__("rdata_008A4E84");
extern NFS_COPY_READONLY Rdata_008A4E94 rdata_008A4E94 __asm__("rdata_008A4E94");
extern NFS_COPY_READONLY Rdata_008A4EA8 rdata_008A4EA8 __asm__("rdata_008A4EA8");
extern NFS_COPY_READONLY Rdata_008A4EBC rdata_008A4EBC __asm__("rdata_008A4EBC");
extern NFS_COPY_READONLY Rdata_008A4EC8 rdata_008A4EC8 __asm__("rdata_008A4EC8");
extern NFS_COPY_READONLY Rdata_008A4EDC rdata_008A4EDC __asm__("rdata_008A4EDC");
extern NFS_COPY_READONLY Rdata_008A4EE8 rdata_008A4EE8 __asm__("rdata_008A4EE8");
extern NFS_COPY_READONLY Rdata_008A4EF4 rdata_008A4EF4 __asm__("rdata_008A4EF4");
extern NFS_COPY_READONLY Rdata_008A4F04 rdata_008A4F04 __asm__("rdata_008A4F04");
extern NFS_COPY_READONLY Rdata_008A4F14 rdata_008A4F14 __asm__("rdata_008A4F14");
extern NFS_COPY_READONLY Rdata_008A4F20 rdata_008A4F20 __asm__("rdata_008A4F20");
extern NFS_COPY_READONLY Rdata_008A4F38 rdata_008A4F38 __asm__("rdata_008A4F38");
extern NFS_COPY_READONLY Rdata_008A4F4C rdata_008A4F4C __asm__("rdata_008A4F4C");
extern NFS_COPY_READONLY Rdata_008A4F5C rdata_008A4F5C __asm__("rdata_008A4F5C");
extern NFS_COPY_READONLY Rdata_008A4F68 rdata_008A4F68 __asm__("rdata_008A4F68");
extern NFS_COPY_READONLY Rdata_008A4F78 rdata_008A4F78 __asm__("rdata_008A4F78");
extern NFS_COPY_READONLY Rdata_008A4F8C rdata_008A4F8C __asm__("rdata_008A4F8C");
extern NFS_COPY_READONLY Rdata_008A4FA0 rdata_008A4FA0 __asm__("rdata_008A4FA0");
extern NFS_COPY_READONLY Rdata_008A4FB0 rdata_008A4FB0 __asm__("rdata_008A4FB0");
extern NFS_COPY_READONLY Rdata_008A4FC0 rdata_008A4FC0 __asm__("rdata_008A4FC0");
extern NFS_COPY_READONLY Rdata_008A4FD8 rdata_008A4FD8 __asm__("rdata_008A4FD8");
extern NFS_COPY_READONLY Rdata_008A4FF0 rdata_008A4FF0 __asm__("rdata_008A4FF0");
extern NFS_COPY_READONLY Rdata_008A5004 rdata_008A5004 __asm__("rdata_008A5004");
extern NFS_COPY_READONLY Rdata_008A5018 rdata_008A5018 __asm__("rdata_008A5018");
extern NFS_COPY_READONLY Rdata_008A5028 rdata_008A5028 __asm__("rdata_008A5028");
extern NFS_COPY_READONLY Rdata_008A5044 rdata_008A5044 __asm__("rdata_008A5044");
extern NFS_COPY_READONLY Rdata_008A5058 rdata_008A5058 __asm__("rdata_008A5058");
extern NFS_COPY_READONLY Rdata_008A5070 rdata_008A5070 __asm__("rdata_008A5070");
extern NFS_COPY_READONLY Rdata_008A5084 rdata_008A5084 __asm__("rdata_008A5084");
extern NFS_COPY_READONLY Rdata_008A5094 rdata_008A5094 __asm__("rdata_008A5094");
extern NFS_COPY_READONLY Rdata_008A50A0 rdata_008A50A0 __asm__("rdata_008A50A0");
extern NFS_COPY_READONLY Rdata_008A50B0 rdata_008A50B0 __asm__("rdata_008A50B0");
extern NFS_COPY_READONLY Rdata_008A50C4 rdata_008A50C4 __asm__("rdata_008A50C4");
extern NFS_COPY_READONLY Rdata_008A50D8 rdata_008A50D8 __asm__("rdata_008A50D8");
extern NFS_COPY_READONLY Rdata_008A50F0 rdata_008A50F0 __asm__("rdata_008A50F0");
extern NFS_COPY_READONLY Rdata_008A510C rdata_008A510C __asm__("rdata_008A510C");
extern NFS_COPY_READONLY Rdata_008A5120 rdata_008A5120 __asm__("rdata_008A5120");
extern NFS_COPY_READONLY Rdata_008A512C rdata_008A512C __asm__("rdata_008A512C");
extern NFS_COPY_READONLY Rdata_008A513C rdata_008A513C __asm__("rdata_008A513C");
extern NFS_COPY_READONLY Rdata_008A5150 rdata_008A5150 __asm__("rdata_008A5150");
extern NFS_COPY_READONLY Rdata_008A5160 rdata_008A5160 __asm__("rdata_008A5160");
extern NFS_COPY_READONLY Rdata_008A5178 rdata_008A5178 __asm__("rdata_008A5178");
extern NFS_COPY_READONLY Rdata_008A5188 rdata_008A5188 __asm__("rdata_008A5188");
extern NFS_COPY_READONLY Rdata_008A519C rdata_008A519C __asm__("rdata_008A519C");
extern NFS_COPY_READONLY Rdata_008A51A8 rdata_008A51A8 __asm__("rdata_008A51A8");
extern NFS_COPY_READONLY Rdata_008A51B8 rdata_008A51B8 __asm__("rdata_008A51B8");
extern NFS_COPY_READONLY Rdata_008A51C8 rdata_008A51C8 __asm__("rdata_008A51C8");
extern NFS_COPY_READONLY Rdata_008A51DC rdata_008A51DC __asm__("rdata_008A51DC");
extern NFS_COPY_READONLY Rdata_008A51F4 rdata_008A51F4 __asm__("rdata_008A51F4");
extern NFS_COPY_READONLY Rdata_008A5200 rdata_008A5200 __asm__("rdata_008A5200");
extern NFS_COPY_READONLY Rdata_008A5208 rdata_008A5208 __asm__("rdata_008A5208");
extern NFS_COPY_READONLY Rdata_008A5218 rdata_008A5218 __asm__("rdata_008A5218");
extern NFS_COPY_READONLY Rdata_008A5230 rdata_008A5230 __asm__("rdata_008A5230");
extern NFS_COPY_READONLY Rdata_008A523C rdata_008A523C __asm__("rdata_008A523C");
extern NFS_COPY_READONLY Rdata_008A5254 rdata_008A5254 __asm__("rdata_008A5254");
extern NFS_COPY_READONLY Rdata_008A525C rdata_008A525C __asm__("rdata_008A525C");
extern NFS_COPY_READONLY Rdata_008A5274 rdata_008A5274 __asm__("rdata_008A5274");
extern NFS_COPY_READONLY Rdata_008A5288 rdata_008A5288 __asm__("rdata_008A5288");
extern NFS_COPY_READONLY Rdata_008A5298 rdata_008A5298 __asm__("rdata_008A5298");
extern NFS_COPY_READONLY Rdata_008A52A0 rdata_008A52A0 __asm__("rdata_008A52A0");
extern NFS_COPY_READONLY Rdata_008A52B4 rdata_008A52B4 __asm__("rdata_008A52B4");
extern NFS_COPY_READONLY Rdata_008A52BC rdata_008A52BC __asm__("rdata_008A52BC");
extern NFS_COPY_READONLY Rdata_008A52C4 rdata_008A52C4 __asm__("rdata_008A52C4");
extern NFS_COPY_READONLY Rdata_008A52D8 rdata_008A52D8 __asm__("rdata_008A52D8");
extern NFS_COPY_READONLY Rdata_008A52E0 rdata_008A52E0 __asm__("rdata_008A52E0");
extern NFS_COPY_READONLY Rdata_008A52EC rdata_008A52EC __asm__("rdata_008A52EC");
extern NFS_COPY_READONLY Rdata_008A5300 rdata_008A5300 __asm__("rdata_008A5300");
extern NFS_COPY_READONLY Rdata_008A5318 rdata_008A5318 __asm__("rdata_008A5318");
extern NFS_COPY_READONLY Rdata_008A5320 rdata_008A5320 __asm__("rdata_008A5320");
extern NFS_COPY_READONLY Rdata_008A5330 rdata_008A5330 __asm__("rdata_008A5330");
extern NFS_COPY_READONLY Rdata_008A5344 rdata_008A5344 __asm__("rdata_008A5344");
extern NFS_COPY_READONLY Rdata_008A534C rdata_008A534C __asm__("rdata_008A534C");
extern NFS_COPY_READONLY Rdata_008A5354 rdata_008A5354 __asm__("rdata_008A5354");
extern NFS_COPY_READONLY uint32_t rdata_008A5368 __asm__("rdata_008A5368");
extern NFS_COPY_READONLY Rdata_008A536C rdata_008A536C __asm__("rdata_008A536C");
extern NFS_COPY_READONLY Rdata_008A5374 rdata_008A5374 __asm__("rdata_008A5374");
extern NFS_COPY_READONLY Rdata_008A6774 rdata_008A6774 __asm__("rdata_008A6774");
extern NFS_COPY_READONLY Rdata_008A6784 rdata_008A6784 __asm__("rdata_008A6784");
extern NFS_COPY_READONLY Rdata_008A6790 rdata_008A6790 __asm__("rdata_008A6790");
extern NFS_COPY_READONLY Rdata_008A6798 rdata_008A6798 __asm__("rdata_008A6798");
extern NFS_COPY_READONLY Rdata_008A67EC rdata_008A67EC __asm__("rdata_008A67EC");
extern NFS_COPY_READONLY Rdata_008A67F4 rdata_008A67F4 __asm__("rdata_008A67F4");
extern NFS_COPY_READONLY Rdata_008A68AC rdata_008A68AC __asm__("rdata_008A68AC");
extern NFS_COPY_READONLY Rdata_008A68B4 rdata_008A68B4 __asm__("rdata_008A68B4");
extern NFS_COPY_READONLY Rdata_008A6D44 rdata_008A6D44 __asm__("rdata_008A6D44");
extern NFS_COPY_READONLY Rdata_008A6D50 rdata_008A6D50 __asm__("rdata_008A6D50");
extern NFS_COPY_READONLY Rdata_008A6E3C rdata_008A6E3C __asm__("rdata_008A6E3C");
extern NFS_COPY_READONLY Rdata_008A6E48 rdata_008A6E48 __asm__("rdata_008A6E48");
extern NFS_COPY_READONLY Rdata_008A7744 rdata_008A7744 __asm__("rdata_008A7744");
extern NFS_COPY_READONLY Rdata_008A774C rdata_008A774C __asm__("rdata_008A774C");
extern NFS_COPY_READONLY Rdata_008A7758 rdata_008A7758 __asm__("rdata_008A7758");
extern NFS_COPY_READONLY Rdata_008A7764 rdata_008A7764 __asm__("rdata_008A7764");
extern NFS_COPY_READONLY Rdata_008A7790 rdata_008A7790 __asm__("rdata_008A7790");
extern NFS_COPY_READONLY Rdata_008A77A0 rdata_008A77A0 __asm__("rdata_008A77A0");
extern NFS_COPY_READONLY Rdata_008A77F8 rdata_008A77F8 __asm__("rdata_008A77F8");
extern NFS_COPY_READONLY Rdata_008A7838 rdata_008A7838 __asm__("rdata_008A7838");
extern NFS_COPY_READONLY Rdata_008A7848 rdata_008A7848 __asm__("rdata_008A7848");
extern NFS_COPY_READONLY Rdata_008A7858 rdata_008A7858 __asm__("rdata_008A7858");
extern NFS_COPY_READONLY Rdata_008A7868 rdata_008A7868 __asm__("rdata_008A7868");
extern NFS_COPY_READONLY Rdata_008A78AC rdata_008A78AC __asm__("rdata_008A78AC");
extern NFS_COPY_READONLY Rdata_008A78E8 rdata_008A78E8 __asm__("rdata_008A78E8");
extern NFS_COPY_READONLY Rdata_008A7918 rdata_008A7918 __asm__("rdata_008A7918");
extern NFS_COPY_READONLY Rdata_008A7924 rdata_008A7924 __asm__("rdata_008A7924");
extern NFS_COPY_READONLY Rdata_008A792C rdata_008A792C __asm__("rdata_008A792C");
extern NFS_COPY_READONLY Rdata_008A7944 rdata_008A7944 __asm__("rdata_008A7944");
extern NFS_COPY_READONLY Rdata_008A7950 rdata_008A7950 __asm__("rdata_008A7950");
extern NFS_COPY_READONLY Rdata_008A795C rdata_008A795C __asm__("rdata_008A795C");
extern NFS_COPY_READONLY Rdata_008A7968 rdata_008A7968 __asm__("rdata_008A7968");
extern NFS_COPY_READONLY Rdata_008A7CB8 rdata_008A7CB8 __asm__("rdata_008A7CB8");
extern NFS_COPY_READONLY Rdata_008A7CC4 rdata_008A7CC4 __asm__("rdata_008A7CC4");
extern NFS_COPY_READONLY Rdata_008A7CD4 rdata_008A7CD4 __asm__("rdata_008A7CD4");
extern NFS_COPY_READONLY Rdata_008A7D04 rdata_008A7D04 __asm__("rdata_008A7D04");
extern NFS_COPY_READONLY Rdata_008AE914 rdata_008AE914 __asm__("rdata_008AE914");
extern NFS_COPY_READONLY Rdata_008B8188 rdata_008B8188 __asm__("rdata_008B8188");
extern NFS_COPY_READONLY Rdata_008B8190 rdata_008B8190 __asm__("rdata_008B8190");
extern NFS_COPY_READONLY Rdata_008B819C rdata_008B819C __asm__("rdata_008B819C");
extern uint32_t data_008F5D74 __asm__("data_008F5D74");
extern Data_008F5E80 data_008F5E80 __asm__("data_008F5E80");
extern Bss_0091E0BC bss_0091E0BC __asm__("bss_0091E0BC");
extern NfsPtr bss_0091E0D4 __asm__("bss_0091E0D4");
extern Bss_0091E140 bss_0091E140 __asm__("bss_0091E140");
extern uint32_t bss_0091F428 __asm__("bss_0091F428");

// The same objects as bytes, for NFS_AT: an address of the object and
// nothing said of its type, as the address was before it had a name.
// A file names an object one way or the other, never both: two
// declarations of one symbol are two objects to GCC.
namespace raw {
extern unsigned char rdata_00894938[] __asm__("rdata_00894938");
extern unsigned char rdata_00897730[] __asm__("rdata_00897730");
extern unsigned char rdata_0089E520[] __asm__("rdata_0089E520");
extern unsigned char rdata_008A3A70[] __asm__("rdata_008A3A70");
extern unsigned char rdata_008A3C00[] __asm__("rdata_008A3C00");
extern unsigned char rdata_008A3C64[] __asm__("rdata_008A3C64");
extern unsigned char rdata_008A3CAC[] __asm__("rdata_008A3CAC");
extern unsigned char rdata_008A3CB4[] __asm__("rdata_008A3CB4");
extern unsigned char rdata_008A3CC0[] __asm__("rdata_008A3CC0");
extern unsigned char rdata_008A3CC8[] __asm__("rdata_008A3CC8");
extern unsigned char rdata_008A3CD0[] __asm__("rdata_008A3CD0");
extern unsigned char rdata_008A3CD8[] __asm__("rdata_008A3CD8");
extern unsigned char rdata_008A3CE4[] __asm__("rdata_008A3CE4");
extern unsigned char rdata_008A3CF4[] __asm__("rdata_008A3CF4");
extern unsigned char rdata_008A3D00[] __asm__("rdata_008A3D00");
extern unsigned char rdata_008A3D08[] __asm__("rdata_008A3D08");
extern unsigned char rdata_008A3D10[] __asm__("rdata_008A3D10");
extern unsigned char rdata_008A3D18[] __asm__("rdata_008A3D18");
extern unsigned char rdata_008A3D24[] __asm__("rdata_008A3D24");
extern unsigned char rdata_008A3EBC[] __asm__("rdata_008A3EBC");
extern unsigned char rdata_008A3EC8[] __asm__("rdata_008A3EC8");
extern unsigned char rdata_008A3ED8[] __asm__("rdata_008A3ED8");
extern unsigned char rdata_008A3EF8[] __asm__("rdata_008A3EF8");
extern unsigned char rdata_008A3F1C[] __asm__("rdata_008A3F1C");
extern unsigned char rdata_008A3F2C[] __asm__("rdata_008A3F2C");
extern unsigned char rdata_008A3F34[] __asm__("rdata_008A3F34");
extern unsigned char rdata_008A3F3C[] __asm__("rdata_008A3F3C");
extern unsigned char rdata_008A3F44[] __asm__("rdata_008A3F44");
extern unsigned char rdata_008A3F50[] __asm__("rdata_008A3F50");
extern unsigned char rdata_008A3F58[] __asm__("rdata_008A3F58");
extern unsigned char rdata_008A3F60[] __asm__("rdata_008A3F60");
extern unsigned char rdata_008A3F68[] __asm__("rdata_008A3F68");
extern unsigned char rdata_008A3F74[] __asm__("rdata_008A3F74");
extern unsigned char rdata_008A3F80[] __asm__("rdata_008A3F80");
extern unsigned char rdata_008A3F8C[] __asm__("rdata_008A3F8C");
extern unsigned char rdata_008A3F98[] __asm__("rdata_008A3F98");
extern unsigned char rdata_008A3FA0[] __asm__("rdata_008A3FA0");
extern unsigned char rdata_008A3FA8[] __asm__("rdata_008A3FA8");
extern unsigned char rdata_008A3FC0[] __asm__("rdata_008A3FC0");
extern unsigned char rdata_008A3FC7[] __asm__("rdata_008A3FC7");
extern unsigned char rdata_008A40C8[] __asm__("rdata_008A40C8");
extern unsigned char rdata_008A40CA[] __asm__("rdata_008A40CA");
extern unsigned char rdata_008A40CC[] __asm__("rdata_008A40CC");
extern unsigned char rdata_008A40D8[] __asm__("rdata_008A40D8");
extern unsigned char rdata_008A40DC[] __asm__("rdata_008A40DC");
extern unsigned char rdata_008A40EC[] __asm__("rdata_008A40EC");
extern unsigned char rdata_008A4100[] __asm__("rdata_008A4100");
extern unsigned char rdata_008A4114[] __asm__("rdata_008A4114");
extern unsigned char rdata_008A412C[] __asm__("rdata_008A412C");
extern unsigned char rdata_008A4138[] __asm__("rdata_008A4138");
extern unsigned char rdata_008A4158[] __asm__("rdata_008A4158");
extern unsigned char rdata_008A4160[] __asm__("rdata_008A4160");
extern unsigned char rdata_008A4168[] __asm__("rdata_008A4168");
extern unsigned char rdata_008A4178[] __asm__("rdata_008A4178");
extern unsigned char rdata_008A4180[] __asm__("rdata_008A4180");
extern unsigned char rdata_008A4188[] __asm__("rdata_008A4188");
extern unsigned char rdata_008A4190[] __asm__("rdata_008A4190");
extern unsigned char rdata_008A4198[] __asm__("rdata_008A4198");
extern unsigned char rdata_008A41BC[] __asm__("rdata_008A41BC");
extern unsigned char rdata_008A41D8[] __asm__("rdata_008A41D8");
extern unsigned char rdata_008A41E4[] __asm__("rdata_008A41E4");
extern unsigned char rdata_008A41FC[] __asm__("rdata_008A41FC");
extern unsigned char rdata_008A420C[] __asm__("rdata_008A420C");
extern unsigned char rdata_008A4214[] __asm__("rdata_008A4214");
extern unsigned char rdata_008A4228[] __asm__("rdata_008A4228");
extern unsigned char rdata_008A423C[] __asm__("rdata_008A423C");
extern unsigned char rdata_008A4268[] __asm__("rdata_008A4268");
extern unsigned char rdata_008A4274[] __asm__("rdata_008A4274");
extern unsigned char rdata_008A427C[] __asm__("rdata_008A427C");
extern unsigned char rdata_008A4298[] __asm__("rdata_008A4298");
extern unsigned char rdata_008A42B8[] __asm__("rdata_008A42B8");
extern unsigned char rdata_008A42E0[] __asm__("rdata_008A42E0");
extern unsigned char rdata_008A42F4[] __asm__("rdata_008A42F4");
extern unsigned char rdata_008A4314[] __asm__("rdata_008A4314");
extern unsigned char rdata_008A4328[] __asm__("rdata_008A4328");
extern unsigned char rdata_008A4340[] __asm__("rdata_008A4340");
extern unsigned char rdata_008A434C[] __asm__("rdata_008A434C");
extern unsigned char rdata_008A4368[] __asm__("rdata_008A4368");
extern unsigned char rdata_008A439C[] __asm__("rdata_008A439C");
extern unsigned char rdata_008A43C4[] __asm__("rdata_008A43C4");
extern unsigned char rdata_008A43DC[] __asm__("rdata_008A43DC");
extern unsigned char rdata_008A43E4[] __asm__("rdata_008A43E4");
extern unsigned char rdata_008A43F0[] __asm__("rdata_008A43F0");
extern unsigned char rdata_008A43F8[] __asm__("rdata_008A43F8");
extern unsigned char rdata_008A4400[] __asm__("rdata_008A4400");
extern unsigned char rdata_008A4408[] __asm__("rdata_008A4408");
extern unsigned char rdata_008A4410[] __asm__("rdata_008A4410");
extern unsigned char rdata_008A4418[] __asm__("rdata_008A4418");
extern unsigned char rdata_008A4420[] __asm__("rdata_008A4420");
extern unsigned char rdata_008A4428[] __asm__("rdata_008A4428");
extern unsigned char rdata_008A4430[] __asm__("rdata_008A4430");
extern unsigned char rdata_008A4438[] __asm__("rdata_008A4438");
extern unsigned char rdata_008A4440[] __asm__("rdata_008A4440");
extern unsigned char rdata_008A4448[] __asm__("rdata_008A4448");
extern unsigned char rdata_008A4454[] __asm__("rdata_008A4454");
extern unsigned char rdata_008A4498[] __asm__("rdata_008A4498");
extern unsigned char rdata_008A44B8[] __asm__("rdata_008A44B8");
extern unsigned char rdata_008A44CC[] __asm__("rdata_008A44CC");
extern unsigned char rdata_008A44F8[] __asm__("rdata_008A44F8");
extern unsigned char rdata_008A4518[] __asm__("rdata_008A4518");
extern unsigned char rdata_008A452C[] __asm__("rdata_008A452C");
extern unsigned char rdata_008A4594[] __asm__("rdata_008A4594");
extern unsigned char rdata_008A45A0[] __asm__("rdata_008A45A0");
extern unsigned char rdata_008A45AC[] __asm__("rdata_008A45AC");
extern unsigned char rdata_008A45E4[] __asm__("rdata_008A45E4");
extern unsigned char rdata_008A461C[] __asm__("rdata_008A461C");
extern unsigned char rdata_008A4624[] __asm__("rdata_008A4624");
extern unsigned char rdata_008A4650[] __asm__("rdata_008A4650");
extern unsigned char rdata_008A4668[] __asm__("rdata_008A4668");
extern unsigned char rdata_008A467C[] __asm__("rdata_008A467C");
extern unsigned char rdata_008A46A4[] __asm__("rdata_008A46A4");
extern unsigned char rdata_008A46C4[] __asm__("rdata_008A46C4");
extern unsigned char rdata_008A46D4[] __asm__("rdata_008A46D4");
extern unsigned char rdata_008A46E4[] __asm__("rdata_008A46E4");
extern unsigned char rdata_008A46F0[] __asm__("rdata_008A46F0");
extern unsigned char rdata_008A4708[] __asm__("rdata_008A4708");
extern unsigned char rdata_008A4720[] __asm__("rdata_008A4720");
extern unsigned char rdata_008A4728[] __asm__("rdata_008A4728");
extern unsigned char rdata_008A4730[] __asm__("rdata_008A4730");
extern unsigned char rdata_008A4738[] __asm__("rdata_008A4738");
extern unsigned char rdata_008A4740[] __asm__("rdata_008A4740");
extern unsigned char rdata_008A4748[] __asm__("rdata_008A4748");
extern unsigned char rdata_008A4770[] __asm__("rdata_008A4770");
extern unsigned char rdata_008A4790[] __asm__("rdata_008A4790");
extern unsigned char rdata_008A47B0[] __asm__("rdata_008A47B0");
extern unsigned char rdata_008A47C4[] __asm__("rdata_008A47C4");
extern unsigned char rdata_008A47D4[] __asm__("rdata_008A47D4");
extern unsigned char rdata_008A481C[] __asm__("rdata_008A481C");
extern unsigned char rdata_008A4824[] __asm__("rdata_008A4824");
extern unsigned char rdata_008A4838[] __asm__("rdata_008A4838");
extern unsigned char rdata_008A4848[] __asm__("rdata_008A4848");
extern unsigned char rdata_008A4860[] __asm__("rdata_008A4860");
extern unsigned char rdata_008A4878[] __asm__("rdata_008A4878");
extern unsigned char rdata_008A4890[] __asm__("rdata_008A4890");
extern unsigned char rdata_008A48A8[] __asm__("rdata_008A48A8");
extern unsigned char rdata_008A48C0[] __asm__("rdata_008A48C0");
extern unsigned char rdata_008A48D8[] __asm__("rdata_008A48D8");
extern unsigned char rdata_008A48F0[] __asm__("rdata_008A48F0");
extern unsigned char rdata_008A4908[] __asm__("rdata_008A4908");
extern unsigned char rdata_008A4920[] __asm__("rdata_008A4920");
extern unsigned char rdata_008A4938[] __asm__("rdata_008A4938");
extern unsigned char rdata_008A4950[] __asm__("rdata_008A4950");
extern unsigned char rdata_008A4968[] __asm__("rdata_008A4968");
extern unsigned char rdata_008A4980[] __asm__("rdata_008A4980");
extern unsigned char rdata_008A4994[] __asm__("rdata_008A4994");
extern unsigned char rdata_008A49B0[] __asm__("rdata_008A49B0");
extern unsigned char rdata_008A49CC[] __asm__("rdata_008A49CC");
extern unsigned char rdata_008A49E8[] __asm__("rdata_008A49E8");
extern unsigned char rdata_008A49F8[] __asm__("rdata_008A49F8");
extern unsigned char rdata_008A4A08[] __asm__("rdata_008A4A08");
extern unsigned char rdata_008A4A18[] __asm__("rdata_008A4A18");
extern unsigned char rdata_008A4A28[] __asm__("rdata_008A4A28");
extern unsigned char rdata_008A4A34[] __asm__("rdata_008A4A34");
extern unsigned char rdata_008A4A48[] __asm__("rdata_008A4A48");
extern unsigned char rdata_008A4A5C[] __asm__("rdata_008A4A5C");
extern unsigned char rdata_008A4A70[] __asm__("rdata_008A4A70");
extern unsigned char rdata_008A4A80[] __asm__("rdata_008A4A80");
extern unsigned char rdata_008A4A90[] __asm__("rdata_008A4A90");
extern unsigned char rdata_008A4A98[] __asm__("rdata_008A4A98");
extern unsigned char rdata_008A4AA8[] __asm__("rdata_008A4AA8");
extern unsigned char rdata_008A4AB8[] __asm__("rdata_008A4AB8");
extern unsigned char rdata_008A4AD0[] __asm__("rdata_008A4AD0");
extern unsigned char rdata_008A4AD8[] __asm__("rdata_008A4AD8");
extern unsigned char rdata_008A4AEC[] __asm__("rdata_008A4AEC");
extern unsigned char rdata_008A4AF4[] __asm__("rdata_008A4AF4");
extern unsigned char rdata_008A4B00[] __asm__("rdata_008A4B00");
extern unsigned char rdata_008A4B0C[] __asm__("rdata_008A4B0C");
extern unsigned char rdata_008A4B18[] __asm__("rdata_008A4B18");
extern unsigned char rdata_008A4B28[] __asm__("rdata_008A4B28");
extern unsigned char rdata_008A4B34[] __asm__("rdata_008A4B34");
extern unsigned char rdata_008A4B44[] __asm__("rdata_008A4B44");
extern unsigned char rdata_008A4B58[] __asm__("rdata_008A4B58");
extern unsigned char rdata_008A4B68[] __asm__("rdata_008A4B68");
extern unsigned char rdata_008A4B78[] __asm__("rdata_008A4B78");
extern unsigned char rdata_008A4B90[] __asm__("rdata_008A4B90");
extern unsigned char rdata_008A4BA4[] __asm__("rdata_008A4BA4");
extern unsigned char rdata_008A4BB4[] __asm__("rdata_008A4BB4");
extern unsigned char rdata_008A4BC0[] __asm__("rdata_008A4BC0");
extern unsigned char rdata_008A4BD4[] __asm__("rdata_008A4BD4");
extern unsigned char rdata_008A4BE4[] __asm__("rdata_008A4BE4");
extern unsigned char rdata_008A4BF8[] __asm__("rdata_008A4BF8");
extern unsigned char rdata_008A4C08[] __asm__("rdata_008A4C08");
extern unsigned char rdata_008A4C14[] __asm__("rdata_008A4C14");
extern unsigned char rdata_008A4C2C[] __asm__("rdata_008A4C2C");
extern unsigned char rdata_008A4C3C[] __asm__("rdata_008A4C3C");
extern unsigned char rdata_008A4C50[] __asm__("rdata_008A4C50");
extern unsigned char rdata_008A4C64[] __asm__("rdata_008A4C64");
extern unsigned char rdata_008A4C7C[] __asm__("rdata_008A4C7C");
extern unsigned char rdata_008A4C88[] __asm__("rdata_008A4C88");
extern unsigned char rdata_008A4C94[] __asm__("rdata_008A4C94");
extern unsigned char rdata_008A4CA0[] __asm__("rdata_008A4CA0");
extern unsigned char rdata_008A4CAC[] __asm__("rdata_008A4CAC");
extern unsigned char rdata_008A4CB8[] __asm__("rdata_008A4CB8");
extern unsigned char rdata_008A4CC8[] __asm__("rdata_008A4CC8");
extern unsigned char rdata_008A4CE0[] __asm__("rdata_008A4CE0");
extern unsigned char rdata_008A4CF0[] __asm__("rdata_008A4CF0");
extern unsigned char rdata_008A4D04[] __asm__("rdata_008A4D04");
extern unsigned char rdata_008A4D14[] __asm__("rdata_008A4D14");
extern unsigned char rdata_008A4D24[] __asm__("rdata_008A4D24");
extern unsigned char rdata_008A4D38[] __asm__("rdata_008A4D38");
extern unsigned char rdata_008A4D48[] __asm__("rdata_008A4D48");
extern unsigned char rdata_008A4D54[] __asm__("rdata_008A4D54");
extern unsigned char rdata_008A4D64[] __asm__("rdata_008A4D64");
extern unsigned char rdata_008A4D74[] __asm__("rdata_008A4D74");
extern unsigned char rdata_008A4D84[] __asm__("rdata_008A4D84");
extern unsigned char rdata_008A4D94[] __asm__("rdata_008A4D94");
extern unsigned char rdata_008A4DA4[] __asm__("rdata_008A4DA4");
extern unsigned char rdata_008A4DB8[] __asm__("rdata_008A4DB8");
extern unsigned char rdata_008A4DC8[] __asm__("rdata_008A4DC8");
extern unsigned char rdata_008A4DDC[] __asm__("rdata_008A4DDC");
extern unsigned char rdata_008A4DF0[] __asm__("rdata_008A4DF0");
extern unsigned char rdata_008A4E00[] __asm__("rdata_008A4E00");
extern unsigned char rdata_008A4E10[] __asm__("rdata_008A4E10");
extern unsigned char rdata_008A4E1C[] __asm__("rdata_008A4E1C");
extern unsigned char rdata_008A4E30[] __asm__("rdata_008A4E30");
extern unsigned char rdata_008A4E44[] __asm__("rdata_008A4E44");
extern unsigned char rdata_008A4E5C[] __asm__("rdata_008A4E5C");
extern unsigned char rdata_008A4E74[] __asm__("rdata_008A4E74");
extern unsigned char rdata_008A4E84[] __asm__("rdata_008A4E84");
extern unsigned char rdata_008A4E94[] __asm__("rdata_008A4E94");
extern unsigned char rdata_008A4EA8[] __asm__("rdata_008A4EA8");
extern unsigned char rdata_008A4EBC[] __asm__("rdata_008A4EBC");
extern unsigned char rdata_008A4EC8[] __asm__("rdata_008A4EC8");
extern unsigned char rdata_008A4EDC[] __asm__("rdata_008A4EDC");
extern unsigned char rdata_008A4EE8[] __asm__("rdata_008A4EE8");
extern unsigned char rdata_008A4EF4[] __asm__("rdata_008A4EF4");
extern unsigned char rdata_008A4F04[] __asm__("rdata_008A4F04");
extern unsigned char rdata_008A4F14[] __asm__("rdata_008A4F14");
extern unsigned char rdata_008A4F20[] __asm__("rdata_008A4F20");
extern unsigned char rdata_008A4F38[] __asm__("rdata_008A4F38");
extern unsigned char rdata_008A4F4C[] __asm__("rdata_008A4F4C");
extern unsigned char rdata_008A4F5C[] __asm__("rdata_008A4F5C");
extern unsigned char rdata_008A4F68[] __asm__("rdata_008A4F68");
extern unsigned char rdata_008A4F78[] __asm__("rdata_008A4F78");
extern unsigned char rdata_008A4F8C[] __asm__("rdata_008A4F8C");
extern unsigned char rdata_008A4FA0[] __asm__("rdata_008A4FA0");
extern unsigned char rdata_008A4FB0[] __asm__("rdata_008A4FB0");
extern unsigned char rdata_008A4FC0[] __asm__("rdata_008A4FC0");
extern unsigned char rdata_008A4FD8[] __asm__("rdata_008A4FD8");
extern unsigned char rdata_008A4FF0[] __asm__("rdata_008A4FF0");
extern unsigned char rdata_008A5004[] __asm__("rdata_008A5004");
extern unsigned char rdata_008A5018[] __asm__("rdata_008A5018");
extern unsigned char rdata_008A5028[] __asm__("rdata_008A5028");
extern unsigned char rdata_008A5044[] __asm__("rdata_008A5044");
extern unsigned char rdata_008A5058[] __asm__("rdata_008A5058");
extern unsigned char rdata_008A5070[] __asm__("rdata_008A5070");
extern unsigned char rdata_008A5084[] __asm__("rdata_008A5084");
extern unsigned char rdata_008A5094[] __asm__("rdata_008A5094");
extern unsigned char rdata_008A50A0[] __asm__("rdata_008A50A0");
extern unsigned char rdata_008A50B0[] __asm__("rdata_008A50B0");
extern unsigned char rdata_008A50C4[] __asm__("rdata_008A50C4");
extern unsigned char rdata_008A50D8[] __asm__("rdata_008A50D8");
extern unsigned char rdata_008A50F0[] __asm__("rdata_008A50F0");
extern unsigned char rdata_008A510C[] __asm__("rdata_008A510C");
extern unsigned char rdata_008A5120[] __asm__("rdata_008A5120");
extern unsigned char rdata_008A512C[] __asm__("rdata_008A512C");
extern unsigned char rdata_008A513C[] __asm__("rdata_008A513C");
extern unsigned char rdata_008A5150[] __asm__("rdata_008A5150");
extern unsigned char rdata_008A5160[] __asm__("rdata_008A5160");
extern unsigned char rdata_008A5178[] __asm__("rdata_008A5178");
extern unsigned char rdata_008A5188[] __asm__("rdata_008A5188");
extern unsigned char rdata_008A519C[] __asm__("rdata_008A519C");
extern unsigned char rdata_008A51A8[] __asm__("rdata_008A51A8");
extern unsigned char rdata_008A51B8[] __asm__("rdata_008A51B8");
extern unsigned char rdata_008A51C8[] __asm__("rdata_008A51C8");
extern unsigned char rdata_008A51DC[] __asm__("rdata_008A51DC");
extern unsigned char rdata_008A51F4[] __asm__("rdata_008A51F4");
extern unsigned char rdata_008A5200[] __asm__("rdata_008A5200");
extern unsigned char rdata_008A5208[] __asm__("rdata_008A5208");
extern unsigned char rdata_008A5218[] __asm__("rdata_008A5218");
extern unsigned char rdata_008A5230[] __asm__("rdata_008A5230");
extern unsigned char rdata_008A523C[] __asm__("rdata_008A523C");
extern unsigned char rdata_008A5254[] __asm__("rdata_008A5254");
extern unsigned char rdata_008A525C[] __asm__("rdata_008A525C");
extern unsigned char rdata_008A5274[] __asm__("rdata_008A5274");
extern unsigned char rdata_008A5288[] __asm__("rdata_008A5288");
extern unsigned char rdata_008A5298[] __asm__("rdata_008A5298");
extern unsigned char rdata_008A52A0[] __asm__("rdata_008A52A0");
extern unsigned char rdata_008A52B4[] __asm__("rdata_008A52B4");
extern unsigned char rdata_008A52BC[] __asm__("rdata_008A52BC");
extern unsigned char rdata_008A52C4[] __asm__("rdata_008A52C4");
extern unsigned char rdata_008A52D8[] __asm__("rdata_008A52D8");
extern unsigned char rdata_008A52E0[] __asm__("rdata_008A52E0");
extern unsigned char rdata_008A52EC[] __asm__("rdata_008A52EC");
extern unsigned char rdata_008A5300[] __asm__("rdata_008A5300");
extern unsigned char rdata_008A5318[] __asm__("rdata_008A5318");
extern unsigned char rdata_008A5320[] __asm__("rdata_008A5320");
extern unsigned char rdata_008A5330[] __asm__("rdata_008A5330");
extern unsigned char rdata_008A5344[] __asm__("rdata_008A5344");
extern unsigned char rdata_008A534C[] __asm__("rdata_008A534C");
extern unsigned char rdata_008A5354[] __asm__("rdata_008A5354");
extern unsigned char rdata_008A5368[] __asm__("rdata_008A5368");
extern unsigned char rdata_008A536C[] __asm__("rdata_008A536C");
extern unsigned char rdata_008A5374[] __asm__("rdata_008A5374");
extern unsigned char rdata_008A6774[] __asm__("rdata_008A6774");
extern unsigned char rdata_008A6784[] __asm__("rdata_008A6784");
extern unsigned char rdata_008A6790[] __asm__("rdata_008A6790");
extern unsigned char rdata_008A6798[] __asm__("rdata_008A6798");
extern unsigned char rdata_008A67EC[] __asm__("rdata_008A67EC");
extern unsigned char rdata_008A67F4[] __asm__("rdata_008A67F4");
extern unsigned char rdata_008A68AC[] __asm__("rdata_008A68AC");
extern unsigned char rdata_008A68B4[] __asm__("rdata_008A68B4");
extern unsigned char rdata_008A6D44[] __asm__("rdata_008A6D44");
extern unsigned char rdata_008A6D50[] __asm__("rdata_008A6D50");
extern unsigned char rdata_008A6E3C[] __asm__("rdata_008A6E3C");
extern unsigned char rdata_008A6E48[] __asm__("rdata_008A6E48");
extern unsigned char rdata_008A7744[] __asm__("rdata_008A7744");
extern unsigned char rdata_008A774C[] __asm__("rdata_008A774C");
extern unsigned char rdata_008A7758[] __asm__("rdata_008A7758");
extern unsigned char rdata_008A7764[] __asm__("rdata_008A7764");
extern unsigned char rdata_008A7790[] __asm__("rdata_008A7790");
extern unsigned char rdata_008A77A0[] __asm__("rdata_008A77A0");
extern unsigned char rdata_008A77F8[] __asm__("rdata_008A77F8");
extern unsigned char rdata_008A7838[] __asm__("rdata_008A7838");
extern unsigned char rdata_008A7848[] __asm__("rdata_008A7848");
extern unsigned char rdata_008A7858[] __asm__("rdata_008A7858");
extern unsigned char rdata_008A7868[] __asm__("rdata_008A7868");
extern unsigned char rdata_008A78AC[] __asm__("rdata_008A78AC");
extern unsigned char rdata_008A78E8[] __asm__("rdata_008A78E8");
extern unsigned char rdata_008A7918[] __asm__("rdata_008A7918");
extern unsigned char rdata_008A7924[] __asm__("rdata_008A7924");
extern unsigned char rdata_008A792C[] __asm__("rdata_008A792C");
extern unsigned char rdata_008A7944[] __asm__("rdata_008A7944");
extern unsigned char rdata_008A7950[] __asm__("rdata_008A7950");
extern unsigned char rdata_008A795C[] __asm__("rdata_008A795C");
extern unsigned char rdata_008A7968[] __asm__("rdata_008A7968");
extern unsigned char rdata_008A7CB8[] __asm__("rdata_008A7CB8");
extern unsigned char rdata_008A7CC4[] __asm__("rdata_008A7CC4");
extern unsigned char rdata_008A7CD4[] __asm__("rdata_008A7CD4");
extern unsigned char rdata_008A7D04[] __asm__("rdata_008A7D04");
extern unsigned char rdata_008AE914[] __asm__("rdata_008AE914");
extern unsigned char rdata_008B8188[] __asm__("rdata_008B8188");
extern unsigned char rdata_008B8190[] __asm__("rdata_008B8190");
extern unsigned char rdata_008B819C[] __asm__("rdata_008B819C");
extern unsigned char data_008F5D74[] __asm__("data_008F5D74");
extern unsigned char data_008F5E80[] __asm__("data_008F5E80");
extern unsigned char bss_0091E0BC[] __asm__("bss_0091E0BC");
extern unsigned char bss_0091E0D4[] __asm__("bss_0091E0D4");
extern unsigned char bss_0091E140[] __asm__("bss_0091E140");
extern unsigned char bss_0091F428[] __asm__("bss_0091F428");
}  // namespace raw

// The original's address of each label: the label is the address.
namespace at {
inline constexpr unsigned rdata_00894938 = 0x00894938u;
inline constexpr unsigned rdata_00897730 = 0x00897730u;
inline constexpr unsigned rdata_0089E520 = 0x0089E520u;
inline constexpr unsigned rdata_008A3A70 = 0x008A3A70u;
inline constexpr unsigned rdata_008A3C00 = 0x008A3C00u;
inline constexpr unsigned rdata_008A3C64 = 0x008A3C64u;
inline constexpr unsigned rdata_008A3CAC = 0x008A3CACu;
inline constexpr unsigned rdata_008A3CB4 = 0x008A3CB4u;
inline constexpr unsigned rdata_008A3CC0 = 0x008A3CC0u;
inline constexpr unsigned rdata_008A3CC8 = 0x008A3CC8u;
inline constexpr unsigned rdata_008A3CD0 = 0x008A3CD0u;
inline constexpr unsigned rdata_008A3CD8 = 0x008A3CD8u;
inline constexpr unsigned rdata_008A3CE4 = 0x008A3CE4u;
inline constexpr unsigned rdata_008A3CF4 = 0x008A3CF4u;
inline constexpr unsigned rdata_008A3D00 = 0x008A3D00u;
inline constexpr unsigned rdata_008A3D08 = 0x008A3D08u;
inline constexpr unsigned rdata_008A3D10 = 0x008A3D10u;
inline constexpr unsigned rdata_008A3D18 = 0x008A3D18u;
inline constexpr unsigned rdata_008A3D24 = 0x008A3D24u;
inline constexpr unsigned rdata_008A3EBC = 0x008A3EBCu;
inline constexpr unsigned rdata_008A3EC8 = 0x008A3EC8u;
inline constexpr unsigned rdata_008A3ED8 = 0x008A3ED8u;
inline constexpr unsigned rdata_008A3EF8 = 0x008A3EF8u;
inline constexpr unsigned rdata_008A3F1C = 0x008A3F1Cu;
inline constexpr unsigned rdata_008A3F2C = 0x008A3F2Cu;
inline constexpr unsigned rdata_008A3F34 = 0x008A3F34u;
inline constexpr unsigned rdata_008A3F3C = 0x008A3F3Cu;
inline constexpr unsigned rdata_008A3F44 = 0x008A3F44u;
inline constexpr unsigned rdata_008A3F50 = 0x008A3F50u;
inline constexpr unsigned rdata_008A3F58 = 0x008A3F58u;
inline constexpr unsigned rdata_008A3F60 = 0x008A3F60u;
inline constexpr unsigned rdata_008A3F68 = 0x008A3F68u;
inline constexpr unsigned rdata_008A3F74 = 0x008A3F74u;
inline constexpr unsigned rdata_008A3F80 = 0x008A3F80u;
inline constexpr unsigned rdata_008A3F8C = 0x008A3F8Cu;
inline constexpr unsigned rdata_008A3F98 = 0x008A3F98u;
inline constexpr unsigned rdata_008A3FA0 = 0x008A3FA0u;
inline constexpr unsigned rdata_008A3FA8 = 0x008A3FA8u;
inline constexpr unsigned rdata_008A3FC0 = 0x008A3FC0u;
inline constexpr unsigned rdata_008A3FC7 = 0x008A3FC7u;
inline constexpr unsigned rdata_008A40C8 = 0x008A40C8u;
inline constexpr unsigned rdata_008A40CA = 0x008A40CAu;
inline constexpr unsigned rdata_008A40CC = 0x008A40CCu;
inline constexpr unsigned rdata_008A40D8 = 0x008A40D8u;
inline constexpr unsigned rdata_008A40DC = 0x008A40DCu;
inline constexpr unsigned rdata_008A40EC = 0x008A40ECu;
inline constexpr unsigned rdata_008A4100 = 0x008A4100u;
inline constexpr unsigned rdata_008A4114 = 0x008A4114u;
inline constexpr unsigned rdata_008A412C = 0x008A412Cu;
inline constexpr unsigned rdata_008A4138 = 0x008A4138u;
inline constexpr unsigned rdata_008A4158 = 0x008A4158u;
inline constexpr unsigned rdata_008A4160 = 0x008A4160u;
inline constexpr unsigned rdata_008A4168 = 0x008A4168u;
inline constexpr unsigned rdata_008A4178 = 0x008A4178u;
inline constexpr unsigned rdata_008A4180 = 0x008A4180u;
inline constexpr unsigned rdata_008A4188 = 0x008A4188u;
inline constexpr unsigned rdata_008A4190 = 0x008A4190u;
inline constexpr unsigned rdata_008A4198 = 0x008A4198u;
inline constexpr unsigned rdata_008A41BC = 0x008A41BCu;
inline constexpr unsigned rdata_008A41D8 = 0x008A41D8u;
inline constexpr unsigned rdata_008A41E4 = 0x008A41E4u;
inline constexpr unsigned rdata_008A41FC = 0x008A41FCu;
inline constexpr unsigned rdata_008A420C = 0x008A420Cu;
inline constexpr unsigned rdata_008A4214 = 0x008A4214u;
inline constexpr unsigned rdata_008A4228 = 0x008A4228u;
inline constexpr unsigned rdata_008A423C = 0x008A423Cu;
inline constexpr unsigned rdata_008A4268 = 0x008A4268u;
inline constexpr unsigned rdata_008A4274 = 0x008A4274u;
inline constexpr unsigned rdata_008A427C = 0x008A427Cu;
inline constexpr unsigned rdata_008A4298 = 0x008A4298u;
inline constexpr unsigned rdata_008A42B8 = 0x008A42B8u;
inline constexpr unsigned rdata_008A42E0 = 0x008A42E0u;
inline constexpr unsigned rdata_008A42F4 = 0x008A42F4u;
inline constexpr unsigned rdata_008A4314 = 0x008A4314u;
inline constexpr unsigned rdata_008A4328 = 0x008A4328u;
inline constexpr unsigned rdata_008A4340 = 0x008A4340u;
inline constexpr unsigned rdata_008A434C = 0x008A434Cu;
inline constexpr unsigned rdata_008A4368 = 0x008A4368u;
inline constexpr unsigned rdata_008A439C = 0x008A439Cu;
inline constexpr unsigned rdata_008A43C4 = 0x008A43C4u;
inline constexpr unsigned rdata_008A43DC = 0x008A43DCu;
inline constexpr unsigned rdata_008A43E4 = 0x008A43E4u;
inline constexpr unsigned rdata_008A43F0 = 0x008A43F0u;
inline constexpr unsigned rdata_008A43F8 = 0x008A43F8u;
inline constexpr unsigned rdata_008A4400 = 0x008A4400u;
inline constexpr unsigned rdata_008A4408 = 0x008A4408u;
inline constexpr unsigned rdata_008A4410 = 0x008A4410u;
inline constexpr unsigned rdata_008A4418 = 0x008A4418u;
inline constexpr unsigned rdata_008A4420 = 0x008A4420u;
inline constexpr unsigned rdata_008A4428 = 0x008A4428u;
inline constexpr unsigned rdata_008A4430 = 0x008A4430u;
inline constexpr unsigned rdata_008A4438 = 0x008A4438u;
inline constexpr unsigned rdata_008A4440 = 0x008A4440u;
inline constexpr unsigned rdata_008A4448 = 0x008A4448u;
inline constexpr unsigned rdata_008A4454 = 0x008A4454u;
inline constexpr unsigned rdata_008A4498 = 0x008A4498u;
inline constexpr unsigned rdata_008A44B8 = 0x008A44B8u;
inline constexpr unsigned rdata_008A44CC = 0x008A44CCu;
inline constexpr unsigned rdata_008A44F8 = 0x008A44F8u;
inline constexpr unsigned rdata_008A4518 = 0x008A4518u;
inline constexpr unsigned rdata_008A452C = 0x008A452Cu;
inline constexpr unsigned rdata_008A4594 = 0x008A4594u;
inline constexpr unsigned rdata_008A45A0 = 0x008A45A0u;
inline constexpr unsigned rdata_008A45AC = 0x008A45ACu;
inline constexpr unsigned rdata_008A45E4 = 0x008A45E4u;
inline constexpr unsigned rdata_008A461C = 0x008A461Cu;
inline constexpr unsigned rdata_008A4624 = 0x008A4624u;
inline constexpr unsigned rdata_008A4650 = 0x008A4650u;
inline constexpr unsigned rdata_008A4668 = 0x008A4668u;
inline constexpr unsigned rdata_008A467C = 0x008A467Cu;
inline constexpr unsigned rdata_008A46A4 = 0x008A46A4u;
inline constexpr unsigned rdata_008A46C4 = 0x008A46C4u;
inline constexpr unsigned rdata_008A46D4 = 0x008A46D4u;
inline constexpr unsigned rdata_008A46E4 = 0x008A46E4u;
inline constexpr unsigned rdata_008A46F0 = 0x008A46F0u;
inline constexpr unsigned rdata_008A4708 = 0x008A4708u;
inline constexpr unsigned rdata_008A4720 = 0x008A4720u;
inline constexpr unsigned rdata_008A4728 = 0x008A4728u;
inline constexpr unsigned rdata_008A4730 = 0x008A4730u;
inline constexpr unsigned rdata_008A4738 = 0x008A4738u;
inline constexpr unsigned rdata_008A4740 = 0x008A4740u;
inline constexpr unsigned rdata_008A4748 = 0x008A4748u;
inline constexpr unsigned rdata_008A4770 = 0x008A4770u;
inline constexpr unsigned rdata_008A4790 = 0x008A4790u;
inline constexpr unsigned rdata_008A47B0 = 0x008A47B0u;
inline constexpr unsigned rdata_008A47C4 = 0x008A47C4u;
inline constexpr unsigned rdata_008A47D4 = 0x008A47D4u;
inline constexpr unsigned rdata_008A481C = 0x008A481Cu;
inline constexpr unsigned rdata_008A4824 = 0x008A4824u;
inline constexpr unsigned rdata_008A4838 = 0x008A4838u;
inline constexpr unsigned rdata_008A4848 = 0x008A4848u;
inline constexpr unsigned rdata_008A4860 = 0x008A4860u;
inline constexpr unsigned rdata_008A4878 = 0x008A4878u;
inline constexpr unsigned rdata_008A4890 = 0x008A4890u;
inline constexpr unsigned rdata_008A48A8 = 0x008A48A8u;
inline constexpr unsigned rdata_008A48C0 = 0x008A48C0u;
inline constexpr unsigned rdata_008A48D8 = 0x008A48D8u;
inline constexpr unsigned rdata_008A48F0 = 0x008A48F0u;
inline constexpr unsigned rdata_008A4908 = 0x008A4908u;
inline constexpr unsigned rdata_008A4920 = 0x008A4920u;
inline constexpr unsigned rdata_008A4938 = 0x008A4938u;
inline constexpr unsigned rdata_008A4950 = 0x008A4950u;
inline constexpr unsigned rdata_008A4968 = 0x008A4968u;
inline constexpr unsigned rdata_008A4980 = 0x008A4980u;
inline constexpr unsigned rdata_008A4994 = 0x008A4994u;
inline constexpr unsigned rdata_008A49B0 = 0x008A49B0u;
inline constexpr unsigned rdata_008A49CC = 0x008A49CCu;
inline constexpr unsigned rdata_008A49E8 = 0x008A49E8u;
inline constexpr unsigned rdata_008A49F8 = 0x008A49F8u;
inline constexpr unsigned rdata_008A4A08 = 0x008A4A08u;
inline constexpr unsigned rdata_008A4A18 = 0x008A4A18u;
inline constexpr unsigned rdata_008A4A28 = 0x008A4A28u;
inline constexpr unsigned rdata_008A4A34 = 0x008A4A34u;
inline constexpr unsigned rdata_008A4A48 = 0x008A4A48u;
inline constexpr unsigned rdata_008A4A5C = 0x008A4A5Cu;
inline constexpr unsigned rdata_008A4A70 = 0x008A4A70u;
inline constexpr unsigned rdata_008A4A80 = 0x008A4A80u;
inline constexpr unsigned rdata_008A4A90 = 0x008A4A90u;
inline constexpr unsigned rdata_008A4A98 = 0x008A4A98u;
inline constexpr unsigned rdata_008A4AA8 = 0x008A4AA8u;
inline constexpr unsigned rdata_008A4AB8 = 0x008A4AB8u;
inline constexpr unsigned rdata_008A4AD0 = 0x008A4AD0u;
inline constexpr unsigned rdata_008A4AD8 = 0x008A4AD8u;
inline constexpr unsigned rdata_008A4AEC = 0x008A4AECu;
inline constexpr unsigned rdata_008A4AF4 = 0x008A4AF4u;
inline constexpr unsigned rdata_008A4B00 = 0x008A4B00u;
inline constexpr unsigned rdata_008A4B0C = 0x008A4B0Cu;
inline constexpr unsigned rdata_008A4B18 = 0x008A4B18u;
inline constexpr unsigned rdata_008A4B28 = 0x008A4B28u;
inline constexpr unsigned rdata_008A4B34 = 0x008A4B34u;
inline constexpr unsigned rdata_008A4B44 = 0x008A4B44u;
inline constexpr unsigned rdata_008A4B58 = 0x008A4B58u;
inline constexpr unsigned rdata_008A4B68 = 0x008A4B68u;
inline constexpr unsigned rdata_008A4B78 = 0x008A4B78u;
inline constexpr unsigned rdata_008A4B90 = 0x008A4B90u;
inline constexpr unsigned rdata_008A4BA4 = 0x008A4BA4u;
inline constexpr unsigned rdata_008A4BB4 = 0x008A4BB4u;
inline constexpr unsigned rdata_008A4BC0 = 0x008A4BC0u;
inline constexpr unsigned rdata_008A4BD4 = 0x008A4BD4u;
inline constexpr unsigned rdata_008A4BE4 = 0x008A4BE4u;
inline constexpr unsigned rdata_008A4BF8 = 0x008A4BF8u;
inline constexpr unsigned rdata_008A4C08 = 0x008A4C08u;
inline constexpr unsigned rdata_008A4C14 = 0x008A4C14u;
inline constexpr unsigned rdata_008A4C2C = 0x008A4C2Cu;
inline constexpr unsigned rdata_008A4C3C = 0x008A4C3Cu;
inline constexpr unsigned rdata_008A4C50 = 0x008A4C50u;
inline constexpr unsigned rdata_008A4C64 = 0x008A4C64u;
inline constexpr unsigned rdata_008A4C7C = 0x008A4C7Cu;
inline constexpr unsigned rdata_008A4C88 = 0x008A4C88u;
inline constexpr unsigned rdata_008A4C94 = 0x008A4C94u;
inline constexpr unsigned rdata_008A4CA0 = 0x008A4CA0u;
inline constexpr unsigned rdata_008A4CAC = 0x008A4CACu;
inline constexpr unsigned rdata_008A4CB8 = 0x008A4CB8u;
inline constexpr unsigned rdata_008A4CC8 = 0x008A4CC8u;
inline constexpr unsigned rdata_008A4CE0 = 0x008A4CE0u;
inline constexpr unsigned rdata_008A4CF0 = 0x008A4CF0u;
inline constexpr unsigned rdata_008A4D04 = 0x008A4D04u;
inline constexpr unsigned rdata_008A4D14 = 0x008A4D14u;
inline constexpr unsigned rdata_008A4D24 = 0x008A4D24u;
inline constexpr unsigned rdata_008A4D38 = 0x008A4D38u;
inline constexpr unsigned rdata_008A4D48 = 0x008A4D48u;
inline constexpr unsigned rdata_008A4D54 = 0x008A4D54u;
inline constexpr unsigned rdata_008A4D64 = 0x008A4D64u;
inline constexpr unsigned rdata_008A4D74 = 0x008A4D74u;
inline constexpr unsigned rdata_008A4D84 = 0x008A4D84u;
inline constexpr unsigned rdata_008A4D94 = 0x008A4D94u;
inline constexpr unsigned rdata_008A4DA4 = 0x008A4DA4u;
inline constexpr unsigned rdata_008A4DB8 = 0x008A4DB8u;
inline constexpr unsigned rdata_008A4DC8 = 0x008A4DC8u;
inline constexpr unsigned rdata_008A4DDC = 0x008A4DDCu;
inline constexpr unsigned rdata_008A4DF0 = 0x008A4DF0u;
inline constexpr unsigned rdata_008A4E00 = 0x008A4E00u;
inline constexpr unsigned rdata_008A4E10 = 0x008A4E10u;
inline constexpr unsigned rdata_008A4E1C = 0x008A4E1Cu;
inline constexpr unsigned rdata_008A4E30 = 0x008A4E30u;
inline constexpr unsigned rdata_008A4E44 = 0x008A4E44u;
inline constexpr unsigned rdata_008A4E5C = 0x008A4E5Cu;
inline constexpr unsigned rdata_008A4E74 = 0x008A4E74u;
inline constexpr unsigned rdata_008A4E84 = 0x008A4E84u;
inline constexpr unsigned rdata_008A4E94 = 0x008A4E94u;
inline constexpr unsigned rdata_008A4EA8 = 0x008A4EA8u;
inline constexpr unsigned rdata_008A4EBC = 0x008A4EBCu;
inline constexpr unsigned rdata_008A4EC8 = 0x008A4EC8u;
inline constexpr unsigned rdata_008A4EDC = 0x008A4EDCu;
inline constexpr unsigned rdata_008A4EE8 = 0x008A4EE8u;
inline constexpr unsigned rdata_008A4EF4 = 0x008A4EF4u;
inline constexpr unsigned rdata_008A4F04 = 0x008A4F04u;
inline constexpr unsigned rdata_008A4F14 = 0x008A4F14u;
inline constexpr unsigned rdata_008A4F20 = 0x008A4F20u;
inline constexpr unsigned rdata_008A4F38 = 0x008A4F38u;
inline constexpr unsigned rdata_008A4F4C = 0x008A4F4Cu;
inline constexpr unsigned rdata_008A4F5C = 0x008A4F5Cu;
inline constexpr unsigned rdata_008A4F68 = 0x008A4F68u;
inline constexpr unsigned rdata_008A4F78 = 0x008A4F78u;
inline constexpr unsigned rdata_008A4F8C = 0x008A4F8Cu;
inline constexpr unsigned rdata_008A4FA0 = 0x008A4FA0u;
inline constexpr unsigned rdata_008A4FB0 = 0x008A4FB0u;
inline constexpr unsigned rdata_008A4FC0 = 0x008A4FC0u;
inline constexpr unsigned rdata_008A4FD8 = 0x008A4FD8u;
inline constexpr unsigned rdata_008A4FF0 = 0x008A4FF0u;
inline constexpr unsigned rdata_008A5004 = 0x008A5004u;
inline constexpr unsigned rdata_008A5018 = 0x008A5018u;
inline constexpr unsigned rdata_008A5028 = 0x008A5028u;
inline constexpr unsigned rdata_008A5044 = 0x008A5044u;
inline constexpr unsigned rdata_008A5058 = 0x008A5058u;
inline constexpr unsigned rdata_008A5070 = 0x008A5070u;
inline constexpr unsigned rdata_008A5084 = 0x008A5084u;
inline constexpr unsigned rdata_008A5094 = 0x008A5094u;
inline constexpr unsigned rdata_008A50A0 = 0x008A50A0u;
inline constexpr unsigned rdata_008A50B0 = 0x008A50B0u;
inline constexpr unsigned rdata_008A50C4 = 0x008A50C4u;
inline constexpr unsigned rdata_008A50D8 = 0x008A50D8u;
inline constexpr unsigned rdata_008A50F0 = 0x008A50F0u;
inline constexpr unsigned rdata_008A510C = 0x008A510Cu;
inline constexpr unsigned rdata_008A5120 = 0x008A5120u;
inline constexpr unsigned rdata_008A512C = 0x008A512Cu;
inline constexpr unsigned rdata_008A513C = 0x008A513Cu;
inline constexpr unsigned rdata_008A5150 = 0x008A5150u;
inline constexpr unsigned rdata_008A5160 = 0x008A5160u;
inline constexpr unsigned rdata_008A5178 = 0x008A5178u;
inline constexpr unsigned rdata_008A5188 = 0x008A5188u;
inline constexpr unsigned rdata_008A519C = 0x008A519Cu;
inline constexpr unsigned rdata_008A51A8 = 0x008A51A8u;
inline constexpr unsigned rdata_008A51B8 = 0x008A51B8u;
inline constexpr unsigned rdata_008A51C8 = 0x008A51C8u;
inline constexpr unsigned rdata_008A51DC = 0x008A51DCu;
inline constexpr unsigned rdata_008A51F4 = 0x008A51F4u;
inline constexpr unsigned rdata_008A5200 = 0x008A5200u;
inline constexpr unsigned rdata_008A5208 = 0x008A5208u;
inline constexpr unsigned rdata_008A5218 = 0x008A5218u;
inline constexpr unsigned rdata_008A5230 = 0x008A5230u;
inline constexpr unsigned rdata_008A523C = 0x008A523Cu;
inline constexpr unsigned rdata_008A5254 = 0x008A5254u;
inline constexpr unsigned rdata_008A525C = 0x008A525Cu;
inline constexpr unsigned rdata_008A5274 = 0x008A5274u;
inline constexpr unsigned rdata_008A5288 = 0x008A5288u;
inline constexpr unsigned rdata_008A5298 = 0x008A5298u;
inline constexpr unsigned rdata_008A52A0 = 0x008A52A0u;
inline constexpr unsigned rdata_008A52B4 = 0x008A52B4u;
inline constexpr unsigned rdata_008A52BC = 0x008A52BCu;
inline constexpr unsigned rdata_008A52C4 = 0x008A52C4u;
inline constexpr unsigned rdata_008A52D8 = 0x008A52D8u;
inline constexpr unsigned rdata_008A52E0 = 0x008A52E0u;
inline constexpr unsigned rdata_008A52EC = 0x008A52ECu;
inline constexpr unsigned rdata_008A5300 = 0x008A5300u;
inline constexpr unsigned rdata_008A5318 = 0x008A5318u;
inline constexpr unsigned rdata_008A5320 = 0x008A5320u;
inline constexpr unsigned rdata_008A5330 = 0x008A5330u;
inline constexpr unsigned rdata_008A5344 = 0x008A5344u;
inline constexpr unsigned rdata_008A534C = 0x008A534Cu;
inline constexpr unsigned rdata_008A5354 = 0x008A5354u;
inline constexpr unsigned rdata_008A5368 = 0x008A5368u;
inline constexpr unsigned rdata_008A536C = 0x008A536Cu;
inline constexpr unsigned rdata_008A5374 = 0x008A5374u;
inline constexpr unsigned rdata_008A6774 = 0x008A6774u;
inline constexpr unsigned rdata_008A6784 = 0x008A6784u;
inline constexpr unsigned rdata_008A6790 = 0x008A6790u;
inline constexpr unsigned rdata_008A6798 = 0x008A6798u;
inline constexpr unsigned rdata_008A67EC = 0x008A67ECu;
inline constexpr unsigned rdata_008A67F4 = 0x008A67F4u;
inline constexpr unsigned rdata_008A68AC = 0x008A68ACu;
inline constexpr unsigned rdata_008A68B4 = 0x008A68B4u;
inline constexpr unsigned rdata_008A6D44 = 0x008A6D44u;
inline constexpr unsigned rdata_008A6D50 = 0x008A6D50u;
inline constexpr unsigned rdata_008A6E3C = 0x008A6E3Cu;
inline constexpr unsigned rdata_008A6E48 = 0x008A6E48u;
inline constexpr unsigned rdata_008A7744 = 0x008A7744u;
inline constexpr unsigned rdata_008A774C = 0x008A774Cu;
inline constexpr unsigned rdata_008A7758 = 0x008A7758u;
inline constexpr unsigned rdata_008A7764 = 0x008A7764u;
inline constexpr unsigned rdata_008A7790 = 0x008A7790u;
inline constexpr unsigned rdata_008A77A0 = 0x008A77A0u;
inline constexpr unsigned rdata_008A77F8 = 0x008A77F8u;
inline constexpr unsigned rdata_008A7838 = 0x008A7838u;
inline constexpr unsigned rdata_008A7848 = 0x008A7848u;
inline constexpr unsigned rdata_008A7858 = 0x008A7858u;
inline constexpr unsigned rdata_008A7868 = 0x008A7868u;
inline constexpr unsigned rdata_008A78AC = 0x008A78ACu;
inline constexpr unsigned rdata_008A78E8 = 0x008A78E8u;
inline constexpr unsigned rdata_008A7918 = 0x008A7918u;
inline constexpr unsigned rdata_008A7924 = 0x008A7924u;
inline constexpr unsigned rdata_008A792C = 0x008A792Cu;
inline constexpr unsigned rdata_008A7944 = 0x008A7944u;
inline constexpr unsigned rdata_008A7950 = 0x008A7950u;
inline constexpr unsigned rdata_008A795C = 0x008A795Cu;
inline constexpr unsigned rdata_008A7968 = 0x008A7968u;
inline constexpr unsigned rdata_008A7CB8 = 0x008A7CB8u;
inline constexpr unsigned rdata_008A7CC4 = 0x008A7CC4u;
inline constexpr unsigned rdata_008A7CD4 = 0x008A7CD4u;
inline constexpr unsigned rdata_008A7D04 = 0x008A7D04u;
inline constexpr unsigned rdata_008AE914 = 0x008AE914u;
inline constexpr unsigned rdata_008B8188 = 0x008B8188u;
inline constexpr unsigned rdata_008B8190 = 0x008B8190u;
inline constexpr unsigned rdata_008B819C = 0x008B819Cu;
inline constexpr unsigned data_008F5D74 = 0x008F5D74u;
inline constexpr unsigned data_008F5E80 = 0x008F5E80u;
inline constexpr unsigned bss_0091E0BC = 0x0091E0BCu;
inline constexpr unsigned bss_0091E0D4 = 0x0091E0D4u;
inline constexpr unsigned bss_0091E140 = 0x0091E140u;
inline constexpr unsigned bss_0091F428 = 0x0091F428u;
}  // namespace at

}  // namespace nfs::copy
