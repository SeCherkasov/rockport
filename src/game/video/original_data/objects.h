// The objects of the copy of the original's data owned by `video`, by
// name: one `extern` declaration per label, of the type its definition has
// in bss.cpp, data.cpp, rdata.cpp, in `nfs::copy`. Code names an object
// here instead of its address in the original: `::nfs::copy::data_008EB1A8`
// for the whole object read with its own type, `NFS_AT(data_008EB290, 0x14)`
// for its address plus an offset (core/original.h). The definitions include
// this header, so a declaration that drifts from its definition does not
// compile. Written by scratchpad/item3/gen_copy.py.
#pragma once

#include "core/original_data/location.h"
#include "core/original_data/copy.h"

namespace nfs::copy {

struct __attribute__((may_alias)) MovieTextureBinding {
    std::uint32_t unk_00[2];
    volatile std::uint32_t unk_08[4];
    void* volatile texture;
    volatile std::uint32_t unk_1c;
};
static_assert(sizeof(MovieTextureBinding) == 0x20);
static_assert(offsetof(MovieTextureBinding, texture) == 0x18);

extern MovieTextureBinding bss_00983E40 __asm__("bss_00983E40");
struct __attribute__((packed)) Bss_009BDDE8 {
    uint64_t unk_00;
    uint64_t unk_08[513];
};
struct __attribute__((packed)) Bss_009BEE08 {
    uint32_t field_00;
    uint32_t field_04;
    uint8_t unk_08[4104];
};
struct __attribute__((packed)) Bss_009BFE20 {
    uint32_t field_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_009BFE28 {
    uint32_t field_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_009C0A30 {
    uint32_t field_00;
    uint8_t unk_04[4];
};

struct __attribute__((packed)) Bss_009C67F0 {
    NfsPtr field_00;
    uint8_t unk_04[12];
};
struct __attribute__((packed)) Bss_009C6800 {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_009C6824 {
    uint32_t unk_00;
    uint8_t unk_04[24];
};
struct __attribute__((packed)) Bss_009C6A6C {
    NfsCodePtr field_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_009C6E00 {
    uint32_t unk_00;
    uint8_t unk_04[12];
};
struct __attribute__((packed)) Data_008FAF18 {
    uint32_t unk_00;
    uint32_t unk_04;
};
struct __attribute__((packed)) Data_00908648_00 {
    uint64_t unk_00;
};
using Data_00908648 = Data_00908648_00[256];
using Data_00908E48 = NfsU64[256];
using Data_00909648 = NfsU64[256];
struct __attribute__((packed)) Data_00909E60 {
    NfsPtr field_00;
    uint32_t unk_04;
    uint8_t unk_08[24];
};
struct __attribute__((packed)) Data_00909EA8 {
    float field_00;
    uint32_t unk_04;
    uint8_t unk_08[32];
    uint32_t unk_28;
    uint8_t unk_2C[32];
    uint32_t unk_4C;
    uint8_t unk_50[32];
    uint32_t unk_70;
    uint8_t unk_74[32];
    uint32_t unk_94;
    uint8_t unk_98[32];
    uint32_t unk_B8;
    uint8_t unk_BC[32];
    uint32_t unk_DC;
    uint8_t unk_E0[32];
    uint32_t unk_100;
    uint8_t unk_104[32];
};
struct __attribute__((packed)) Data_00909FCC_04 {
    uint32_t unk_00;
    uint32_t unk_04;
    uint32_t unk_08;
    uint32_t unk_0C;
    uint32_t unk_10;
    uint32_t unk_14;
    uint32_t unk_18;
    uint32_t unk_1C;
    uint32_t unk_20;
};
struct __attribute__((packed)) Data_00909FCC {
    uint32_t unk_00;
    Data_00909FCC_04 field_04[7];
};
struct __attribute__((packed)) Data_0090A0D0 {
    uint32_t unk_00;
    uint32_t unk_04[63];
};
using Data_0090A1D0 = uint32_t[64];
struct __attribute__((packed)) Data_0090B220 {
    uint64_t unk_00;
    uint8_t unk_08[8];
};
struct __attribute__((packed)) Data_0090B230 {
    uint64_t unk_00;
    uint8_t unk_08[8];
};
struct __attribute__((packed)) Data_0090B240 {
    uint64_t unk_00;
    uint8_t unk_08[8];
};
struct __attribute__((packed)) Data_0090B250 {
    uint64_t unk_00;
    uint8_t unk_08[8];
};
struct __attribute__((packed)) Data_0090B260 {
    uint64_t unk_00;
    uint8_t unk_08[8];
    uint32_t unk_10[2];
    uint8_t unk_18[8];
};
struct __attribute__((packed)) Data_0090B280 {
    uint64_t unk_00;
    uint8_t unk_08[8];
};
struct __attribute__((packed)) Data_0090B290 {
    uint64_t unk_00;
    uint8_t unk_08[8];
};
struct __attribute__((packed)) Data_0090B2A0 {
    char field_00[9];
    uint8_t unk_09[7];
};
struct __attribute__((packed)) Data_0090B2B0 {
    char field_00[9];
    uint8_t unk_09[7];
};
struct __attribute__((packed)) Data_0090B2C0 {
    uint64_t unk_00;
    uint8_t unk_08[8];
};
struct __attribute__((packed)) Data_0090B2D0 {
    uint64_t unk_00;
    uint8_t unk_08[8];
};
struct __attribute__((packed)) Data_0090B2E0 {
    uint64_t unk_00;
    uint8_t unk_08[8];
};
struct __attribute__((packed)) Data_0090B2F0 {
    uint64_t unk_00;
    uint8_t unk_08[8];
    uint32_t unk_10[4];
};
using Rdata_00894238 = NfsCodePtr[5];
struct __attribute__((packed)) Rdata_008A2AF4 {
    char field_00[18];
    uint8_t unk_12[2];
    uint32_t unk_14;
    uint32_t unk_18;
    uint32_t unk_1C[6];
};
struct __attribute__((packed)) Rdata_008C2510 {
    NfsCodePtr field_00[27];
    uint8_t unk_6C[4];
    NfsCodePtr field_70[2];
};
using Rdata_008C2588 = NfsCodePtr[53];
struct __attribute__((packed)) Rdata_008C2664 {
    char field_00[6];
    uint8_t unk_06[6];
    NfsCodePtr field_0C[29];
};
struct __attribute__((packed)) Rdata_008C26E4 {
    char field_00[22];
    uint8_t unk_16[2];
};
struct __attribute__((packed)) Rdata_008C26FC {
    char field_00[22];
    uint8_t unk_16[2];
};
struct __attribute__((packed)) Rdata_008C2724 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008C272C {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008C2734 {
    char field_00[7];
    uint8_t unk_07[1];
    uint32_t unk_08;
};
struct __attribute__((packed)) Rdata_008C274C {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_008C2758 {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_008C2764 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008C277C {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_008C2788 {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_008C27D4 {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_008C27E8 {
    char field_00[103];
    uint8_t unk_67[1];
    NfsCodePtr field_68[6];
};
struct __attribute__((packed)) Rdata_008C2868 {
    char field_00[97];
    uint8_t unk_61[7];
};
struct __attribute__((packed)) Rdata_008C28D0 {
    char field_00[94];
    uint8_t unk_5E[2];
    NfsCodePtr field_60[6];
};
struct __attribute__((packed)) Rdata_008C2948 {
    char field_00[13];
    uint8_t unk_0D[3];
    uint32_t unk_10[4];
    // The word after the relocated Huffman table preserves the legacy phase.
    uint32_t retainedTail;
};
static_assert(sizeof(Rdata_008C2948) == 0x24);
struct __attribute__((packed)) Rdata_008C374C {
    uint32_t unk_00;
    uint32_t unk_04[62];
};
using Rdata_008C3848 = char[8];
struct __attribute__((packed)) Rdata_008C3870 {
    double field_00;
    char field_08[14];
    uint8_t unk_16[2];
};
struct __attribute__((packed)) Rdata_008C3888 {
    char field_00[14];
    uint8_t unk_0E[2];
};
using Rdata_008C38B8 = uint32_t[64];
using Rdata_008C39B8 = uint32_t[64];
using Rdata_008C3AB8 = uint32_t[64];
using Rdata_008C3BB8 = uint32_t[64];
using Rdata_008C3CB8 = uint32_t[64];
using Rdata_008C3DB8 = uint32_t[64];
struct __attribute__((packed)) Rdata_008C3EB8 {
    uint32_t unk_00;
    uint16_t unk_04[62];
};
struct __attribute__((packed)) Rdata_008C3F38 {
    uint32_t unk_00;
    uint16_t unk_04[62];
};
using Rdata_008C3FB8 = uint32_t[64];
using Rdata_008C40B8 = uint32_t[64];
using Rdata_008C41B8 = uint32_t[64];
using Rdata_008C42B8 = uint32_t[64];
using Rdata_008C43B8 = uint32_t[64];
using Rdata_008C47B8 = uint32_t[2];
using Rdata_008C4850 = char[76];
struct __attribute__((packed)) Rdata_008C48A8 {
    char field_00[9];
    uint8_t unk_09[3];
    uint32_t unk_0C;
};
struct __attribute__((packed)) Rdata_008C48B8 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_008C48C4 {
    char field_00[10];
    uint8_t unk_0A[2];
};
using Rdata_008C4990 = uint32_t[66];
using Rdata_008C4A98 = uint32_t[64];
using Rdata_008C4B98 = uint32_t[12];
using Rdata_008C4BC8 = uint32_t[98];
using Rdata_008C4D50 = uint32_t[16];
using Rdata_008C4D90 = uint32_t[34];
using Rdata_008C5260 = uint8_t[24];
using Rdata_008C5278 = uint32_t[16];
struct __attribute__((packed)) Rdata_008C52B8_1C8 {
    uint32_t field_00[2];
    uint8_t field_08[16];
};
struct __attribute__((packed)) Rdata_008C52B8 {
    uint8_t field_00[456];
    Rdata_008C52B8_1C8 field_1C8[7];
    uint32_t field_270[2];
    uint8_t field_278[12];
};
struct __attribute__((packed)) Rdata_008C553C {
    uint16_t unk_00;
    uint8_t unk_02[2];
};
struct __attribute__((packed)) Rdata_008C5540_08 {
    uint8_t unk_00;
    uint8_t unk_01;
    uint8_t unk_02[2];
    uint32_t unk_04[4];
};
struct __attribute__((packed)) Rdata_008C5540 {
    uint16_t unk_00;
    uint8_t unk_02[2];
    uint32_t unk_04;
    Rdata_008C5540_08 field_08[4];
    uint8_t unk_58;
    uint8_t unk_59;
    uint8_t unk_5A[3];
};
struct __attribute__((packed)) Rdata_008C559D {
    char field_00[6];
    uint8_t unk_06;
    uint32_t unk_07[134];
    uint8_t unk_21F[12];
    uint32_t unk_22B[80];
    uint32_t unk_36B;
    uint32_t unk_36F[18];
    uint8_t unk_3B7[12];
};
struct __attribute__((packed)) Group_008C5540 {
    Rdata_008C5540 rdata_008C5540;
    Rdata_008C559D rdata_008C559D;
};
struct __attribute__((packed)) Rdata_008C5960 {
    uint64_t unk_00;
    uint8_t unk_08[8];
};
struct __attribute__((packed)) Rdata_008C5970 {
    uint64_t unk_00;
    uint8_t unk_08[8];
};
struct __attribute__((packed)) Rdata_008C5980 {
    uint64_t unk_00;
    uint8_t unk_08[8];
};
struct __attribute__((packed)) Rdata_008C5990 {
    uint64_t unk_00;
    uint8_t unk_08[8];
};
struct __attribute__((packed)) Rdata_008C59A0 {
    uint64_t unk_00;
    uint8_t unk_08[8];
};
struct __attribute__((packed)) Rdata_008C59B0 {
    uint64_t unk_00;
    uint8_t unk_08[8];
};
struct __attribute__((packed)) Rdata_008C59C0 {
    uint64_t unk_00;
    uint8_t unk_08[8];
};
struct __attribute__((packed)) Rdata_008C59D0 {
    uint64_t unk_00;
    uint8_t unk_08[8];
};
struct __attribute__((packed)) Rdata_008C59E0 {
    uint64_t unk_00;
    uint8_t unk_08[8];
};
struct __attribute__((packed)) Rdata_008C59F0 {
    uint64_t unk_00;
    uint8_t unk_08[8];
};
struct __attribute__((packed)) Rdata_008C5A00 {
    uint64_t unk_00;
    uint8_t unk_08[8];
};
struct __attribute__((packed)) Rdata_008C5A10 {
    uint64_t unk_00;
    uint8_t unk_08[8];
};
struct __attribute__((packed)) Rdata_008C5A20 {
    uint64_t unk_00;
    uint8_t unk_08[8];
};
struct __attribute__((packed)) Rdata_008C5A30 {
    uint64_t unk_00;
    uint8_t unk_08[8];
    uint32_t unk_10[2];
    uint8_t unk_18[8];
};
struct __attribute__((packed)) Rdata_008C5A50 {
    uint64_t unk_00;
    uint8_t unk_08[8];
};
extern NFS_COPY_READONLY Rdata_00894238 rdata_00894238 __asm__("rdata_00894238");
extern NFS_COPY_READONLY Rdata_008A2AF4 rdata_008A2AF4 __asm__("rdata_008A2AF4");
extern NFS_COPY_READONLY Rdata_008C2510 rdata_008C2510 __asm__("rdata_008C2510");
extern NFS_COPY_READONLY Rdata_008C2588 rdata_008C2588 __asm__("rdata_008C2588");
extern NFS_COPY_READONLY Rdata_008C2664 rdata_008C2664 __asm__("rdata_008C2664");
extern NFS_COPY_READONLY Rdata_008C26E4 rdata_008C26E4 __asm__("rdata_008C26E4");
extern NFS_COPY_READONLY Rdata_008C26FC rdata_008C26FC __asm__("rdata_008C26FC");
extern NFS_COPY_READONLY Rdata_008C2724 rdata_008C2724 __asm__("rdata_008C2724");
extern NFS_COPY_READONLY Rdata_008C272C rdata_008C272C __asm__("rdata_008C272C");
extern NFS_COPY_READONLY Rdata_008C2734 rdata_008C2734 __asm__("rdata_008C2734");
extern NFS_COPY_READONLY Rdata_008C274C rdata_008C274C __asm__("rdata_008C274C");
extern NFS_COPY_READONLY Rdata_008C2758 rdata_008C2758 __asm__("rdata_008C2758");
extern NFS_COPY_READONLY Rdata_008C2764 rdata_008C2764 __asm__("rdata_008C2764");
extern NFS_COPY_READONLY Rdata_008C277C rdata_008C277C __asm__("rdata_008C277C");
extern NFS_COPY_READONLY Rdata_008C2788 rdata_008C2788 __asm__("rdata_008C2788");
extern NFS_COPY_READONLY float rdata_008C2790 __asm__("rdata_008C2790");
extern NFS_COPY_READONLY float rdata_008C2794 __asm__("rdata_008C2794");
extern NFS_COPY_READONLY float rdata_008C2798 __asm__("rdata_008C2798");
extern NFS_COPY_READONLY Rdata_008C27D4 rdata_008C27D4 __asm__("rdata_008C27D4");
extern NFS_COPY_READONLY Rdata_008C27E8 rdata_008C27E8 __asm__("rdata_008C27E8");
extern NFS_COPY_READONLY Rdata_008C2868 rdata_008C2868 __asm__("rdata_008C2868");
extern NFS_COPY_READONLY Rdata_008C28D0 rdata_008C28D0 __asm__("rdata_008C28D0");
extern NFS_COPY_READONLY Rdata_008C2948 rdata_008C2948 __asm__("rdata_008C2948");
extern NFS_COPY_READONLY Rdata_008C374C rdata_008C374C __asm__("rdata_008C374C");
extern NFS_COPY_READONLY Rdata_008C3848 rdata_008C3848 __asm__("rdata_008C3848");
extern NFS_COPY_READONLY NfsDouble rdata_008C3850 __asm__("rdata_008C3850");
extern NFS_COPY_READONLY NfsDouble rdata_008C3858 __asm__("rdata_008C3858");
extern NFS_COPY_READONLY NfsDouble rdata_008C3860 __asm__("rdata_008C3860");
extern NFS_COPY_READONLY NfsDouble rdata_008C3868 __asm__("rdata_008C3868");
extern NFS_COPY_READONLY Rdata_008C3870 rdata_008C3870 __asm__("rdata_008C3870");
extern NFS_COPY_READONLY Rdata_008C3888 rdata_008C3888 __asm__("rdata_008C3888");
extern NFS_COPY_READONLY NfsDouble rdata_008C3898 __asm__("rdata_008C3898");
extern NFS_COPY_READONLY Rdata_008C38B8 rdata_008C38B8 __asm__("rdata_008C38B8");
extern NFS_COPY_READONLY Rdata_008C39B8 rdata_008C39B8 __asm__("rdata_008C39B8");
extern NFS_COPY_READONLY Rdata_008C3AB8 rdata_008C3AB8 __asm__("rdata_008C3AB8");
extern NFS_COPY_READONLY Rdata_008C3BB8 rdata_008C3BB8 __asm__("rdata_008C3BB8");
extern NFS_COPY_READONLY Rdata_008C3CB8 rdata_008C3CB8 __asm__("rdata_008C3CB8");
extern NFS_COPY_READONLY Rdata_008C3DB8 rdata_008C3DB8 __asm__("rdata_008C3DB8");
extern NFS_COPY_READONLY Rdata_008C3EB8 rdata_008C3EB8 __asm__("rdata_008C3EB8");
extern NFS_COPY_READONLY Rdata_008C3F38 rdata_008C3F38 __asm__("rdata_008C3F38");
extern NFS_COPY_READONLY Rdata_008C3FB8 rdata_008C3FB8 __asm__("rdata_008C3FB8");
extern NFS_COPY_READONLY Rdata_008C40B8 rdata_008C40B8 __asm__("rdata_008C40B8");
extern NFS_COPY_READONLY Rdata_008C41B8 rdata_008C41B8 __asm__("rdata_008C41B8");
extern NFS_COPY_READONLY Rdata_008C42B8 rdata_008C42B8 __asm__("rdata_008C42B8");
extern NFS_COPY_READONLY Rdata_008C43B8 rdata_008C43B8 __asm__("rdata_008C43B8");
extern NFS_COPY_READONLY Rdata_008C47B8 rdata_008C47B8 __asm__("rdata_008C47B8");
extern NFS_COPY_READONLY NfsDouble rdata_008C47C0 __asm__("rdata_008C47C0");
extern NFS_COPY_READONLY Rdata_008C4850 rdata_008C4850 __asm__("rdata_008C4850");
extern NFS_COPY_READONLY Rdata_008C48A8 rdata_008C48A8 __asm__("rdata_008C48A8");
extern NFS_COPY_READONLY Rdata_008C48B8 rdata_008C48B8 __asm__("rdata_008C48B8");
extern NFS_COPY_READONLY Rdata_008C48C4 rdata_008C48C4 __asm__("rdata_008C48C4");
extern NFS_COPY_READONLY Rdata_008C4990 rdata_008C4990 __asm__("rdata_008C4990");
extern NFS_COPY_READONLY Rdata_008C4A98 rdata_008C4A98 __asm__("rdata_008C4A98");
extern NFS_COPY_READONLY Rdata_008C4B98 rdata_008C4B98 __asm__("rdata_008C4B98");
extern NFS_COPY_READONLY Rdata_008C4BC8 rdata_008C4BC8 __asm__("rdata_008C4BC8");
extern NFS_COPY_READONLY Rdata_008C4D50 rdata_008C4D50 __asm__("rdata_008C4D50");
extern NFS_COPY_READONLY Rdata_008C4D90 rdata_008C4D90 __asm__("rdata_008C4D90");
extern NFS_COPY_READONLY Rdata_008C5260 rdata_008C5260 __asm__("rdata_008C5260");
extern NFS_COPY_READONLY Rdata_008C5278 rdata_008C5278 __asm__("rdata_008C5278");
extern NFS_COPY_READONLY Rdata_008C52B8 rdata_008C52B8 __asm__("rdata_008C52B8");
extern NFS_COPY_READONLY Rdata_008C553C rdata_008C553C __asm__("rdata_008C553C");
extern NFS_COPY_READONLY Rdata_008C5540 rdata_008C5540 __asm__("rdata_008C5540");
extern NFS_COPY_READONLY Rdata_008C559D rdata_008C559D __asm__("rdata_008C559D");
extern NFS_COPY_READONLY Rdata_008C5960 rdata_008C5960 __asm__("rdata_008C5960");
extern NFS_COPY_READONLY Rdata_008C5970 rdata_008C5970 __asm__("rdata_008C5970");
extern NFS_COPY_READONLY Rdata_008C5980 rdata_008C5980 __asm__("rdata_008C5980");
extern NFS_COPY_READONLY Rdata_008C5990 rdata_008C5990 __asm__("rdata_008C5990");
extern NFS_COPY_READONLY Rdata_008C59A0 rdata_008C59A0 __asm__("rdata_008C59A0");
extern NFS_COPY_READONLY Rdata_008C59B0 rdata_008C59B0 __asm__("rdata_008C59B0");
extern NFS_COPY_READONLY Rdata_008C59C0 rdata_008C59C0 __asm__("rdata_008C59C0");
extern NFS_COPY_READONLY Rdata_008C59D0 rdata_008C59D0 __asm__("rdata_008C59D0");
extern NFS_COPY_READONLY Rdata_008C59E0 rdata_008C59E0 __asm__("rdata_008C59E0");
extern NFS_COPY_READONLY Rdata_008C59F0 rdata_008C59F0 __asm__("rdata_008C59F0");
extern NFS_COPY_READONLY Rdata_008C5A00 rdata_008C5A00 __asm__("rdata_008C5A00");
extern NFS_COPY_READONLY Rdata_008C5A10 rdata_008C5A10 __asm__("rdata_008C5A10");
extern NFS_COPY_READONLY Rdata_008C5A20 rdata_008C5A20 __asm__("rdata_008C5A20");
extern NFS_COPY_READONLY Rdata_008C5A30 rdata_008C5A30 __asm__("rdata_008C5A30");
extern NFS_COPY_READONLY Rdata_008C5A50 rdata_008C5A50 __asm__("rdata_008C5A50");
extern NFS_COPY_READONLY NfsU64 rdata_008C5A60 __asm__("rdata_008C5A60");
extern Data_008FAF18 data_008FAF18 __asm__("data_008FAF18");
extern Data_00908648 data_00908648 __asm__("data_00908648");
extern Data_00908E48 data_00908E48 __asm__("data_00908E48");
extern Data_00909648 data_00909648 __asm__("data_00909648");
extern NfsU64 data_00909E48 __asm__("data_00909E48");
extern NfsPtr data_00909E50 __asm__("data_00909E50");
extern Data_00909E60 data_00909E60 __asm__("data_00909E60");
extern uint32_t data_00909E80 __asm__("data_00909E80");
extern NfsPtr data_00909E84 __asm__("data_00909E84");
extern NfsDouble data_00909E88 __asm__("data_00909E88");
extern NfsDouble data_00909E90 __asm__("data_00909E90");
extern uint32_t data_00909E98 __asm__("data_00909E98");
extern float data_00909E9C __asm__("data_00909E9C");
extern float data_00909EA0 __asm__("data_00909EA0");
extern float data_00909EA4 __asm__("data_00909EA4");
extern Data_00909EA8 data_00909EA8 __asm__("data_00909EA8");
extern Data_00909FCC data_00909FCC __asm__("data_00909FCC");
extern uint32_t data_0090A0CC __asm__("data_0090A0CC");
extern Data_0090A0D0 data_0090A0D0 __asm__("data_0090A0D0");
extern Data_0090A1D0 data_0090A1D0 __asm__("data_0090A1D0");
extern Data_0090B220 data_0090B220 __asm__("data_0090B220");
extern Data_0090B230 data_0090B230 __asm__("data_0090B230");
extern Data_0090B240 data_0090B240 __asm__("data_0090B240");
extern Data_0090B250 data_0090B250 __asm__("data_0090B250");
extern Data_0090B260 data_0090B260 __asm__("data_0090B260");
extern Data_0090B280 data_0090B280 __asm__("data_0090B280");
extern Data_0090B290 data_0090B290 __asm__("data_0090B290");
extern Data_0090B2A0 data_0090B2A0 __asm__("data_0090B2A0");
extern Data_0090B2B0 data_0090B2B0 __asm__("data_0090B2B0");
extern Data_0090B2C0 data_0090B2C0 __asm__("data_0090B2C0");
extern Data_0090B2D0 data_0090B2D0 __asm__("data_0090B2D0");
extern Data_0090B2E0 data_0090B2E0 __asm__("data_0090B2E0");
extern Data_0090B2F0 data_0090B2F0 __asm__("data_0090B2F0");
extern NfsU64 bss_009BDDE0 __asm__("bss_009BDDE0");
extern Bss_009BDDE8 bss_009BDDE8 __asm__("bss_009BDDE8");
extern uint32_t bss_009BEDF8 __asm__("bss_009BEDF8");
extern uint32_t bss_009BEDFC __asm__("bss_009BEDFC");
extern NfsU64 bss_009BEE00 __asm__("bss_009BEE00");
extern Bss_009BEE08 bss_009BEE08 __asm__("bss_009BEE08");
extern uint32_t bss_009BFE18 __asm__("bss_009BFE18");
extern uint32_t bss_009BFE1C __asm__("bss_009BFE1C");
extern Bss_009BFE20 bss_009BFE20 __asm__("bss_009BFE20");
extern Bss_009BFE28 bss_009BFE28 __asm__("bss_009BFE28");
extern Bss_009C0A30 bss_009C0A30 __asm__("bss_009C0A30");
extern uint32_t bss_009C123C __asm__("bss_009C123C");
extern NfsPtr bss_009C1948 __asm__("bss_009C1948");
extern uint32_t bss_009C1AB0 __asm__("bss_009C1AB0");
extern uint32_t bss_009C67E4 __asm__("bss_009C67E4");
extern NfsPtr bss_009C67E8 __asm__("bss_009C67E8");
extern uint32_t bss_009C67EC __asm__("bss_009C67EC");
extern Bss_009C67F0 bss_009C67F0 __asm__("bss_009C67F0");
extern Bss_009C6800 bss_009C6800 __asm__("bss_009C6800");
extern NfsCodePtr bss_009C6808 __asm__("bss_009C6808");
extern NfsCodePtr bss_009C680C __asm__("bss_009C680C");
extern NfsCodePtr bss_009C6810 __asm__("bss_009C6810");
extern uint32_t bss_009C6814 __asm__("bss_009C6814");
extern NfsCodePtr bss_009C6818 __asm__("bss_009C6818");
extern NfsCodePtr bss_009C681C __asm__("bss_009C681C");
extern uint32_t bss_009C6820 __asm__("bss_009C6820");
extern Bss_009C6824 bss_009C6824 __asm__("bss_009C6824");
extern NfsCodePtr bss_009C6A64 __asm__("bss_009C6A64");
extern NfsCodePtr bss_009C6A68 __asm__("bss_009C6A68");
extern Bss_009C6A6C bss_009C6A6C __asm__("bss_009C6A6C");
extern NfsCodePtr bss_009C6A74 __asm__("bss_009C6A74");
extern Bss_009C6E00 bss_009C6E00 __asm__("bss_009C6E00");

// The same objects as bytes, for NFS_AT: an address of the object and
// nothing said of its type, as the address was before it had a name.
// A file names an object one way or the other, never both: two
// declarations of one symbol are two objects to GCC.
namespace raw {
extern unsigned char bss_00983E40[] __asm__("bss_00983E40");
extern unsigned char rdata_00894238[] __asm__("rdata_00894238");
extern unsigned char rdata_008A2AF4[] __asm__("rdata_008A2AF4");
extern unsigned char rdata_008C2510[] __asm__("rdata_008C2510");
extern unsigned char rdata_008C2588[] __asm__("rdata_008C2588");
extern unsigned char rdata_008C2664[] __asm__("rdata_008C2664");
extern unsigned char rdata_008C26E4[] __asm__("rdata_008C26E4");
extern unsigned char rdata_008C26FC[] __asm__("rdata_008C26FC");
extern unsigned char rdata_008C2724[] __asm__("rdata_008C2724");
extern unsigned char rdata_008C272C[] __asm__("rdata_008C272C");
extern unsigned char rdata_008C2734[] __asm__("rdata_008C2734");
extern unsigned char rdata_008C274C[] __asm__("rdata_008C274C");
extern unsigned char rdata_008C2758[] __asm__("rdata_008C2758");
extern unsigned char rdata_008C2764[] __asm__("rdata_008C2764");
extern unsigned char rdata_008C277C[] __asm__("rdata_008C277C");
extern unsigned char rdata_008C2788[] __asm__("rdata_008C2788");
extern unsigned char rdata_008C2790[] __asm__("rdata_008C2790");
extern unsigned char rdata_008C2794[] __asm__("rdata_008C2794");
extern unsigned char rdata_008C2798[] __asm__("rdata_008C2798");
extern unsigned char rdata_008C27D4[] __asm__("rdata_008C27D4");
extern unsigned char rdata_008C27E8[] __asm__("rdata_008C27E8");
extern unsigned char rdata_008C2868[] __asm__("rdata_008C2868");
extern unsigned char rdata_008C28D0[] __asm__("rdata_008C28D0");
extern unsigned char rdata_008C2948[] __asm__("rdata_008C2948");
extern unsigned char rdata_008C374C[] __asm__("rdata_008C374C");
extern unsigned char rdata_008C3848[] __asm__("rdata_008C3848");
extern unsigned char rdata_008C3850[] __asm__("rdata_008C3850");
extern unsigned char rdata_008C3858[] __asm__("rdata_008C3858");
extern unsigned char rdata_008C3860[] __asm__("rdata_008C3860");
extern unsigned char rdata_008C3868[] __asm__("rdata_008C3868");
extern unsigned char rdata_008C3870[] __asm__("rdata_008C3870");
extern unsigned char rdata_008C3888[] __asm__("rdata_008C3888");
extern unsigned char rdata_008C3898[] __asm__("rdata_008C3898");
extern unsigned char rdata_008C38B8[] __asm__("rdata_008C38B8");
extern unsigned char rdata_008C39B8[] __asm__("rdata_008C39B8");
extern unsigned char rdata_008C3AB8[] __asm__("rdata_008C3AB8");
extern unsigned char rdata_008C3BB8[] __asm__("rdata_008C3BB8");
extern unsigned char rdata_008C3CB8[] __asm__("rdata_008C3CB8");
extern unsigned char rdata_008C3DB8[] __asm__("rdata_008C3DB8");
extern unsigned char rdata_008C3EB8[] __asm__("rdata_008C3EB8");
extern unsigned char rdata_008C3F38[] __asm__("rdata_008C3F38");
extern unsigned char rdata_008C3FB8[] __asm__("rdata_008C3FB8");
extern unsigned char rdata_008C40B8[] __asm__("rdata_008C40B8");
extern unsigned char rdata_008C41B8[] __asm__("rdata_008C41B8");
extern unsigned char rdata_008C42B8[] __asm__("rdata_008C42B8");
extern unsigned char rdata_008C43B8[] __asm__("rdata_008C43B8");
extern unsigned char rdata_008C47B8[] __asm__("rdata_008C47B8");
extern unsigned char rdata_008C47C0[] __asm__("rdata_008C47C0");
extern unsigned char rdata_008C4850[] __asm__("rdata_008C4850");
extern unsigned char rdata_008C48A8[] __asm__("rdata_008C48A8");
extern unsigned char rdata_008C48B8[] __asm__("rdata_008C48B8");
extern unsigned char rdata_008C48C4[] __asm__("rdata_008C48C4");
extern unsigned char rdata_008C4990[] __asm__("rdata_008C4990");
extern unsigned char rdata_008C4A98[] __asm__("rdata_008C4A98");
extern unsigned char rdata_008C4B98[] __asm__("rdata_008C4B98");
extern unsigned char rdata_008C4BC8[] __asm__("rdata_008C4BC8");
extern unsigned char rdata_008C4D50[] __asm__("rdata_008C4D50");
extern unsigned char rdata_008C4D90[] __asm__("rdata_008C4D90");
extern unsigned char rdata_008C5260[] __asm__("rdata_008C5260");
extern unsigned char rdata_008C5278[] __asm__("rdata_008C5278");
extern unsigned char rdata_008C52B8[] __asm__("rdata_008C52B8");
extern unsigned char rdata_008C553C[] __asm__("rdata_008C553C");
extern unsigned char rdata_008C5540[] __asm__("rdata_008C5540");
extern unsigned char rdata_008C559D[] __asm__("rdata_008C559D");
extern unsigned char rdata_008C5960[] __asm__("rdata_008C5960");
extern unsigned char rdata_008C5970[] __asm__("rdata_008C5970");
extern unsigned char rdata_008C5980[] __asm__("rdata_008C5980");
extern unsigned char rdata_008C5990[] __asm__("rdata_008C5990");
extern unsigned char rdata_008C59A0[] __asm__("rdata_008C59A0");
extern unsigned char rdata_008C59B0[] __asm__("rdata_008C59B0");
extern unsigned char rdata_008C59C0[] __asm__("rdata_008C59C0");
extern unsigned char rdata_008C59D0[] __asm__("rdata_008C59D0");
extern unsigned char rdata_008C59E0[] __asm__("rdata_008C59E0");
extern unsigned char rdata_008C59F0[] __asm__("rdata_008C59F0");
extern unsigned char rdata_008C5A00[] __asm__("rdata_008C5A00");
extern unsigned char rdata_008C5A10[] __asm__("rdata_008C5A10");
extern unsigned char rdata_008C5A20[] __asm__("rdata_008C5A20");
extern unsigned char rdata_008C5A30[] __asm__("rdata_008C5A30");
extern unsigned char rdata_008C5A50[] __asm__("rdata_008C5A50");
extern unsigned char rdata_008C5A60[] __asm__("rdata_008C5A60");
extern unsigned char data_008FAF18[] __asm__("data_008FAF18");
extern unsigned char data_00908648[] __asm__("data_00908648");
extern unsigned char data_00908E48[] __asm__("data_00908E48");
extern unsigned char data_00909648[] __asm__("data_00909648");
extern unsigned char data_00909E48[] __asm__("data_00909E48");
extern unsigned char data_00909E50[] __asm__("data_00909E50");
extern unsigned char data_00909E60[] __asm__("data_00909E60");
extern unsigned char data_00909E80[] __asm__("data_00909E80");
extern unsigned char data_00909E84[] __asm__("data_00909E84");
extern unsigned char data_00909E88[] __asm__("data_00909E88");
extern unsigned char data_00909E90[] __asm__("data_00909E90");
extern unsigned char data_00909E98[] __asm__("data_00909E98");
extern unsigned char data_00909E9C[] __asm__("data_00909E9C");
extern unsigned char data_00909EA0[] __asm__("data_00909EA0");
extern unsigned char data_00909EA4[] __asm__("data_00909EA4");
extern unsigned char data_00909EA8[] __asm__("data_00909EA8");
extern unsigned char data_00909FCC[] __asm__("data_00909FCC");
extern unsigned char data_0090A0CC[] __asm__("data_0090A0CC");
extern unsigned char data_0090A0D0[] __asm__("data_0090A0D0");
extern unsigned char data_0090A1D0[] __asm__("data_0090A1D0");
extern unsigned char data_0090B220[] __asm__("data_0090B220");
extern unsigned char data_0090B230[] __asm__("data_0090B230");
extern unsigned char data_0090B240[] __asm__("data_0090B240");
extern unsigned char data_0090B250[] __asm__("data_0090B250");
extern unsigned char data_0090B260[] __asm__("data_0090B260");
extern unsigned char data_0090B280[] __asm__("data_0090B280");
extern unsigned char data_0090B290[] __asm__("data_0090B290");
extern unsigned char data_0090B2A0[] __asm__("data_0090B2A0");
extern unsigned char data_0090B2B0[] __asm__("data_0090B2B0");
extern unsigned char data_0090B2C0[] __asm__("data_0090B2C0");
extern unsigned char data_0090B2D0[] __asm__("data_0090B2D0");
extern unsigned char data_0090B2E0[] __asm__("data_0090B2E0");
extern unsigned char data_0090B2F0[] __asm__("data_0090B2F0");
extern unsigned char bss_009BDDE0[] __asm__("bss_009BDDE0");
extern unsigned char bss_009BDDE8[] __asm__("bss_009BDDE8");
extern unsigned char bss_009BEDF8[] __asm__("bss_009BEDF8");
extern unsigned char bss_009BEDFC[] __asm__("bss_009BEDFC");
extern unsigned char bss_009BEE00[] __asm__("bss_009BEE00");
extern unsigned char bss_009BEE08[] __asm__("bss_009BEE08");
extern unsigned char bss_009BFE18[] __asm__("bss_009BFE18");
extern unsigned char bss_009BFE1C[] __asm__("bss_009BFE1C");
extern unsigned char bss_009BFE20[] __asm__("bss_009BFE20");
extern unsigned char bss_009BFE28[] __asm__("bss_009BFE28");
extern unsigned char bss_009C0A30[] __asm__("bss_009C0A30");
extern unsigned char bss_009C123C[] __asm__("bss_009C123C");
extern unsigned char bss_009C1948[] __asm__("bss_009C1948");
extern unsigned char bss_009C1AB0[] __asm__("bss_009C1AB0");
extern unsigned char bss_009C67E4[] __asm__("bss_009C67E4");
extern unsigned char bss_009C67E8[] __asm__("bss_009C67E8");
extern unsigned char bss_009C67EC[] __asm__("bss_009C67EC");
extern unsigned char bss_009C67F0[] __asm__("bss_009C67F0");
extern unsigned char bss_009C6800[] __asm__("bss_009C6800");
extern unsigned char bss_009C6808[] __asm__("bss_009C6808");
extern unsigned char bss_009C680C[] __asm__("bss_009C680C");
extern unsigned char bss_009C6810[] __asm__("bss_009C6810");
extern unsigned char bss_009C6814[] __asm__("bss_009C6814");
extern unsigned char bss_009C6818[] __asm__("bss_009C6818");
extern unsigned char bss_009C681C[] __asm__("bss_009C681C");
extern unsigned char bss_009C6820[] __asm__("bss_009C6820");
extern unsigned char bss_009C6824[] __asm__("bss_009C6824");
extern unsigned char bss_009C6A64[] __asm__("bss_009C6A64");
extern unsigned char bss_009C6A68[] __asm__("bss_009C6A68");
extern unsigned char bss_009C6A6C[] __asm__("bss_009C6A6C");
extern unsigned char bss_009C6A74[] __asm__("bss_009C6A74");
extern unsigned char bss_009C6E00[] __asm__("bss_009C6E00");
}  // namespace raw

// The original's address of each label: the label is the address.
namespace at {
inline constexpr unsigned bss_00983E40 = 0x00983E40u;
inline constexpr unsigned rdata_00894238 = 0x00894238u;
inline constexpr unsigned rdata_008A2AF4 = 0x008A2AF4u;
inline constexpr unsigned rdata_008C2510 = 0x008C2510u;
inline constexpr unsigned rdata_008C2588 = 0x008C2588u;
inline constexpr unsigned rdata_008C2664 = 0x008C2664u;
inline constexpr unsigned rdata_008C26E4 = 0x008C26E4u;
inline constexpr unsigned rdata_008C26FC = 0x008C26FCu;
inline constexpr unsigned rdata_008C2724 = 0x008C2724u;
inline constexpr unsigned rdata_008C272C = 0x008C272Cu;
inline constexpr unsigned rdata_008C2734 = 0x008C2734u;
inline constexpr unsigned rdata_008C274C = 0x008C274Cu;
inline constexpr unsigned rdata_008C2758 = 0x008C2758u;
inline constexpr unsigned rdata_008C2764 = 0x008C2764u;
inline constexpr unsigned rdata_008C277C = 0x008C277Cu;
inline constexpr unsigned rdata_008C2788 = 0x008C2788u;
inline constexpr unsigned rdata_008C2790 = 0x008C2790u;
inline constexpr unsigned rdata_008C2794 = 0x008C2794u;
inline constexpr unsigned rdata_008C2798 = 0x008C2798u;
inline constexpr unsigned rdata_008C27D4 = 0x008C27D4u;
inline constexpr unsigned rdata_008C27E8 = 0x008C27E8u;
inline constexpr unsigned rdata_008C2868 = 0x008C2868u;
inline constexpr unsigned rdata_008C28D0 = 0x008C28D0u;
inline constexpr unsigned rdata_008C2948 = 0x008C2948u;
inline constexpr unsigned rdata_008C374C = 0x008C374Cu;
inline constexpr unsigned rdata_008C3848 = 0x008C3848u;
inline constexpr unsigned rdata_008C3850 = 0x008C3850u;
inline constexpr unsigned rdata_008C3858 = 0x008C3858u;
inline constexpr unsigned rdata_008C3860 = 0x008C3860u;
inline constexpr unsigned rdata_008C3868 = 0x008C3868u;
inline constexpr unsigned rdata_008C3870 = 0x008C3870u;
inline constexpr unsigned rdata_008C3888 = 0x008C3888u;
inline constexpr unsigned rdata_008C3898 = 0x008C3898u;
inline constexpr unsigned rdata_008C38B8 = 0x008C38B8u;
inline constexpr unsigned rdata_008C39B8 = 0x008C39B8u;
inline constexpr unsigned rdata_008C3AB8 = 0x008C3AB8u;
inline constexpr unsigned rdata_008C3BB8 = 0x008C3BB8u;
inline constexpr unsigned rdata_008C3CB8 = 0x008C3CB8u;
inline constexpr unsigned rdata_008C3DB8 = 0x008C3DB8u;
inline constexpr unsigned rdata_008C3EB8 = 0x008C3EB8u;
inline constexpr unsigned rdata_008C3F38 = 0x008C3F38u;
inline constexpr unsigned rdata_008C3FB8 = 0x008C3FB8u;
inline constexpr unsigned rdata_008C40B8 = 0x008C40B8u;
inline constexpr unsigned rdata_008C41B8 = 0x008C41B8u;
inline constexpr unsigned rdata_008C42B8 = 0x008C42B8u;
inline constexpr unsigned rdata_008C43B8 = 0x008C43B8u;
inline constexpr unsigned rdata_008C47B8 = 0x008C47B8u;
inline constexpr unsigned rdata_008C47C0 = 0x008C47C0u;
inline constexpr unsigned rdata_008C47C8 = 0x008C47C8u;
inline constexpr unsigned rdata_008C4850 = 0x008C4850u;
inline constexpr unsigned rdata_008C48A8 = 0x008C48A8u;
inline constexpr unsigned rdata_008C48B8 = 0x008C48B8u;
inline constexpr unsigned rdata_008C48C4 = 0x008C48C4u;
inline constexpr unsigned rdata_008C4990 = 0x008C4990u;
inline constexpr unsigned rdata_008C4A98 = 0x008C4A98u;
inline constexpr unsigned rdata_008C4B98 = 0x008C4B98u;
inline constexpr unsigned rdata_008C4BC8 = 0x008C4BC8u;
inline constexpr unsigned rdata_008C4D50 = 0x008C4D50u;
inline constexpr unsigned rdata_008C4D90 = 0x008C4D90u;
inline constexpr unsigned rdata_008C5260 = 0x008C5260u;
inline constexpr unsigned rdata_008C5278 = 0x008C5278u;
inline constexpr unsigned rdata_008C52B8 = 0x008C52B8u;
inline constexpr unsigned rdata_008C553C = 0x008C553Cu;
inline constexpr unsigned rdata_008C5540 = 0x008C5540u;
inline constexpr unsigned rdata_008C559D = 0x008C559Du;
inline constexpr unsigned rdata_008C5960 = 0x008C5960u;
inline constexpr unsigned rdata_008C5970 = 0x008C5970u;
inline constexpr unsigned rdata_008C5980 = 0x008C5980u;
inline constexpr unsigned rdata_008C5990 = 0x008C5990u;
inline constexpr unsigned rdata_008C59A0 = 0x008C59A0u;
inline constexpr unsigned rdata_008C59B0 = 0x008C59B0u;
inline constexpr unsigned rdata_008C59C0 = 0x008C59C0u;
inline constexpr unsigned rdata_008C59D0 = 0x008C59D0u;
inline constexpr unsigned rdata_008C59E0 = 0x008C59E0u;
inline constexpr unsigned rdata_008C59F0 = 0x008C59F0u;
inline constexpr unsigned rdata_008C5A00 = 0x008C5A00u;
inline constexpr unsigned rdata_008C5A10 = 0x008C5A10u;
inline constexpr unsigned rdata_008C5A20 = 0x008C5A20u;
inline constexpr unsigned rdata_008C5A30 = 0x008C5A30u;
inline constexpr unsigned rdata_008C5A50 = 0x008C5A50u;
inline constexpr unsigned rdata_008C5A60 = 0x008C5A60u;
inline constexpr unsigned data_008FAF18 = 0x008FAF18u;
inline constexpr unsigned data_00908648 = 0x00908648u;
inline constexpr unsigned data_00908E48 = 0x00908E48u;
inline constexpr unsigned data_00909648 = 0x00909648u;
inline constexpr unsigned data_00909E48 = 0x00909E48u;
inline constexpr unsigned data_00909E50 = 0x00909E50u;
inline constexpr unsigned data_00909E60 = 0x00909E60u;
inline constexpr unsigned data_00909E80 = 0x00909E80u;
inline constexpr unsigned data_00909E84 = 0x00909E84u;
inline constexpr unsigned data_00909E88 = 0x00909E88u;
inline constexpr unsigned data_00909E90 = 0x00909E90u;
inline constexpr unsigned data_00909E98 = 0x00909E98u;
inline constexpr unsigned data_00909E9C = 0x00909E9Cu;
inline constexpr unsigned data_00909EA0 = 0x00909EA0u;
inline constexpr unsigned data_00909EA4 = 0x00909EA4u;
inline constexpr unsigned data_00909EA8 = 0x00909EA8u;
inline constexpr unsigned data_00909FCC = 0x00909FCCu;
inline constexpr unsigned data_0090A0CC = 0x0090A0CCu;
inline constexpr unsigned data_0090A0D0 = 0x0090A0D0u;
inline constexpr unsigned data_0090A1D0 = 0x0090A1D0u;
inline constexpr unsigned data_0090B220 = 0x0090B220u;
inline constexpr unsigned data_0090B230 = 0x0090B230u;
inline constexpr unsigned data_0090B240 = 0x0090B240u;
inline constexpr unsigned data_0090B250 = 0x0090B250u;
inline constexpr unsigned data_0090B260 = 0x0090B260u;
inline constexpr unsigned data_0090B280 = 0x0090B280u;
inline constexpr unsigned data_0090B290 = 0x0090B290u;
inline constexpr unsigned data_0090B2A0 = 0x0090B2A0u;
inline constexpr unsigned data_0090B2B0 = 0x0090B2B0u;
inline constexpr unsigned data_0090B2C0 = 0x0090B2C0u;
inline constexpr unsigned data_0090B2D0 = 0x0090B2D0u;
inline constexpr unsigned data_0090B2E0 = 0x0090B2E0u;
inline constexpr unsigned data_0090B2F0 = 0x0090B2F0u;
inline constexpr unsigned bss_009BDDE0 = 0x009BDDE0u;
inline constexpr unsigned bss_009BDDE8 = 0x009BDDE8u;
inline constexpr unsigned bss_009BEDF8 = 0x009BEDF8u;
inline constexpr unsigned bss_009BEDFC = 0x009BEDFCu;
inline constexpr unsigned bss_009BEE00 = 0x009BEE00u;
inline constexpr unsigned bss_009BEE08 = 0x009BEE08u;
inline constexpr unsigned bss_009BFE18 = 0x009BFE18u;
inline constexpr unsigned bss_009BFE1C = 0x009BFE1Cu;
inline constexpr unsigned bss_009BFE20 = 0x009BFE20u;
inline constexpr unsigned bss_009BFE28 = 0x009BFE28u;
inline constexpr unsigned bss_009C0A30 = 0x009C0A30u;
inline constexpr unsigned bss_009C123C = 0x009C123Cu;
inline constexpr unsigned bss_009C1948 = 0x009C1948u;
inline constexpr unsigned bss_009C1AB0 = 0x009C1AB0u;
inline constexpr unsigned bss_009C67E4 = 0x009C67E4u;
inline constexpr unsigned bss_009C67E8 = 0x009C67E8u;
inline constexpr unsigned bss_009C67EC = 0x009C67ECu;
inline constexpr unsigned bss_009C67F0 = 0x009C67F0u;
inline constexpr unsigned bss_009C6800 = 0x009C6800u;
inline constexpr unsigned bss_009C6808 = 0x009C6808u;
inline constexpr unsigned bss_009C680C = 0x009C680Cu;
inline constexpr unsigned bss_009C6810 = 0x009C6810u;
inline constexpr unsigned bss_009C6814 = 0x009C6814u;
inline constexpr unsigned bss_009C6818 = 0x009C6818u;
inline constexpr unsigned bss_009C681C = 0x009C681Cu;
inline constexpr unsigned bss_009C6820 = 0x009C6820u;
inline constexpr unsigned bss_009C6824 = 0x009C6824u;
inline constexpr unsigned bss_009C6A64 = 0x009C6A64u;
inline constexpr unsigned bss_009C6A68 = 0x009C6A68u;
inline constexpr unsigned bss_009C6A6C = 0x009C6A6Cu;
inline constexpr unsigned bss_009C6A74 = 0x009C6A74u;
inline constexpr unsigned bss_009C6E00 = 0x009C6E00u;
}  // namespace at

}  // namespace nfs::copy

namespace nfs::video {

inline constexpr auto kSharedMovieTextureBinding = NFS_COPY_LOCATION(bss_00983E40);

}  // namespace nfs::video
