// The objects of the copy of the original's data owned by `input`, by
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
struct __attribute__((packed)) Bss_0091F14E {
    uint8_t unk_00;
    uint8_t unk_01[1];
};
struct __attribute__((packed)) Group_0091F14C {
    uint8_t bss_0091F14C;
    uint8_t bss_0091F14D;
    Bss_0091F14E bss_0091F14E;
};
struct __attribute__((packed)) Bss_0091F1D6 {
    uint8_t unk_00;
    uint8_t unk_01[1];
};
struct __attribute__((packed)) Group_0091F1D4 {
    uint8_t bss_0091F1D4;
    uint8_t bss_0091F1D5;
    Bss_0091F1D6 bss_0091F1D6;
};
struct __attribute__((packed)) Bss_0091F1DE {
    uint8_t unk_00;
    uint8_t unk_01[1];
};
struct __attribute__((packed)) Group_0091F1DC {
    uint8_t bss_0091F1DC;
    uint8_t bss_0091F1DD;
    Bss_0091F1DE bss_0091F1DE;
};
struct __attribute__((packed)) Rdata_008A7D20 {
    char field_00[15];
    uint8_t unk_0F[1];
};
using Rdata_008A7D30 = char[12];
struct __attribute__((packed)) Rdata_008A7D3C {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_008A8460 {
    char field_00[34];
    uint8_t unk_22[2];
};
struct __attribute__((packed)) Rdata_008A8484 {
    char field_00[29];
    uint8_t unk_1D[3];
};
struct __attribute__((packed)) Rdata_008A84A4 {
    char field_00[22];
    uint8_t unk_16[2];
};
struct __attribute__((packed)) Rdata_008A84BC {
    char field_00[22];
    uint8_t unk_16[2];
};
struct __attribute__((packed)) Rdata_008A84D4 {
    char field_00[27];
    uint8_t unk_1B[1];
};
struct __attribute__((packed)) Rdata_008A84F0 {
    char field_00[35];
    uint8_t unk_23[1];
};
struct __attribute__((packed)) Rdata_008A8514 {
    char field_00[30];
    uint8_t unk_1E[2];
};
struct __attribute__((packed)) Rdata_008A8534 {
    char field_00[33];
    uint8_t unk_21[3];
};
using Rdata_008A8558 = char[28];
using Rdata_008A8574 = char[24];
using Rdata_008A858C = char[24];
struct __attribute__((packed)) Rdata_008A85A4 {
    char field_00[25];
    uint8_t unk_19[3];
};
struct __attribute__((packed)) Rdata_008A85C0 {
    char field_00[22];
    uint8_t unk_16[2];
};
struct __attribute__((packed)) Rdata_008A8E20 {
    char field_00[18];
    uint8_t unk_12[2];
};
struct __attribute__((packed)) Rdata_008A8E34 {
    char field_00[17];
    uint8_t unk_11[3];
};
using Rdata_008AB610 = NfsCodePtr[31];
struct __attribute__((packed)) Rdata_008ADFE0 {
    double field_00;
    uint32_t unk_08[17];
    uint8_t unk_4C[20];
    uint32_t unk_60[6];
    uint8_t unk_78[8];
    uint32_t unk_80[5];
    uint8_t unk_94[116];
    uint32_t unk_108;
};
struct __attribute__((packed)) Rdata_008AFBB0 {
    char field_00[92];
    uint8_t unk_5C[4];
};
struct __attribute__((packed)) Rdata_008AFC10 {
    char field_00[71];
    uint8_t unk_47[1];
};
struct __attribute__((packed)) Rdata_008AFC58 {
    char field_00[63];
    uint8_t unk_3F[1];
};
struct __attribute__((packed)) Rdata_008AFC98 {
    char field_00[57];
    uint8_t unk_39[3];
};
struct __attribute__((packed)) Rdata_008AFCD4 {
    char field_00[27];
    uint8_t unk_1B[1];
};
struct __attribute__((packed)) Rdata_008AFCF0 {
    char field_00[36];
    uint8_t unk_24[4];
};
struct __attribute__((packed)) Rdata_008AFD18 {
    char field_00[74];
    uint8_t unk_4A[2];
};
struct __attribute__((packed)) Rdata_008AFD64 {
    char field_00[54];
    uint8_t unk_36[6];
};
using Rdata_008AFDA0 = char[72];
struct __attribute__((packed)) Rdata_008AFDE8 {
    char field_00[51];
    uint8_t unk_33[1];
};
struct __attribute__((packed)) Rdata_008AFE1C {
    char field_00[50];
    uint8_t unk_32[2];
};
struct __attribute__((packed)) Rdata_008AFE50 {
    char field_00[55];
    uint8_t unk_37[1];
};
struct __attribute__((packed)) Rdata_008AFE88 {
    char field_00[54];
    uint8_t unk_36[2];
};
struct __attribute__((packed)) Rdata_008AFF00 {
    char field_00[61];
    uint8_t unk_3D[3];
};
struct __attribute__((packed)) Rdata_008AFF40 {
    char field_00[61];
    uint8_t unk_3D[3];
};
using Rdata_008AFF80 = char[36];
struct __attribute__((packed)) Rdata_008AFFA4 {
    char field_00[59];
    uint8_t unk_3B[1];
};
using Rdata_008B0024 = char[28];
struct __attribute__((packed)) Rdata_008C814C {
    char field_00[47];
    uint8_t unk_2F[1];
};
// Registered PlayerInterface.
struct __attribute__((packed)) Rdata_008AC12C {
    NfsCodePtr slots[6];
    uint8_t padding[4];
};
static_assert(sizeof(Rdata_008AC12C) == 0x1c);
// InputPlayer and DragInputPlayer interface tables.
using Rdata_008AC658 = NfsCodePtr[76];
static_assert(sizeof(Rdata_008AC658) == 0x130);

extern NFS_COPY_READONLY Rdata_008AC12C NFS_COPY_NAME(rdata_008AC12C);
extern NFS_COPY_READONLY Rdata_008AC658 NFS_COPY_NAME(rdata_008AC658);

extern NFS_COPY_READONLY NfsDouble rdata_00897A30 __asm__("rdata_00897A30");
extern NFS_COPY_READONLY Rdata_008A7D20 rdata_008A7D20 __asm__("rdata_008A7D20");
extern NFS_COPY_READONLY Rdata_008A7D30 rdata_008A7D30 __asm__("rdata_008A7D30");
extern NFS_COPY_READONLY Rdata_008A7D3C rdata_008A7D3C __asm__("rdata_008A7D3C");
extern NFS_COPY_READONLY Rdata_008A8460 rdata_008A8460 __asm__("rdata_008A8460");
extern NFS_COPY_READONLY Rdata_008A8484 rdata_008A8484 __asm__("rdata_008A8484");
extern NFS_COPY_READONLY Rdata_008A84A4 rdata_008A84A4 __asm__("rdata_008A84A4");
extern NFS_COPY_READONLY Rdata_008A84BC rdata_008A84BC __asm__("rdata_008A84BC");
extern NFS_COPY_READONLY Rdata_008A84D4 rdata_008A84D4 __asm__("rdata_008A84D4");
extern NFS_COPY_READONLY Rdata_008A84F0 rdata_008A84F0 __asm__("rdata_008A84F0");
extern NFS_COPY_READONLY Rdata_008A8514 rdata_008A8514 __asm__("rdata_008A8514");
extern NFS_COPY_READONLY Rdata_008A8534 rdata_008A8534 __asm__("rdata_008A8534");
extern NFS_COPY_READONLY Rdata_008A8558 rdata_008A8558 __asm__("rdata_008A8558");
extern NFS_COPY_READONLY Rdata_008A8574 rdata_008A8574 __asm__("rdata_008A8574");
extern NFS_COPY_READONLY Rdata_008A858C rdata_008A858C __asm__("rdata_008A858C");
extern NFS_COPY_READONLY Rdata_008A85A4 rdata_008A85A4 __asm__("rdata_008A85A4");
extern NFS_COPY_READONLY Rdata_008A85C0 rdata_008A85C0 __asm__("rdata_008A85C0");
extern NFS_COPY_READONLY Rdata_008A8E20 rdata_008A8E20 __asm__("rdata_008A8E20");
extern NFS_COPY_READONLY Rdata_008A8E34 rdata_008A8E34 __asm__("rdata_008A8E34");
extern NFS_COPY_READONLY Rdata_008AB610 rdata_008AB610 __asm__("rdata_008AB610");
extern NFS_COPY_READONLY Rdata_008ADFE0 rdata_008ADFE0 __asm__("rdata_008ADFE0");
extern NFS_COPY_READONLY Rdata_008AFBB0 rdata_008AFBB0 __asm__("rdata_008AFBB0");
extern NFS_COPY_READONLY Rdata_008AFC10 rdata_008AFC10 __asm__("rdata_008AFC10");
extern NFS_COPY_READONLY Rdata_008AFC58 rdata_008AFC58 __asm__("rdata_008AFC58");
extern NFS_COPY_READONLY Rdata_008AFC98 rdata_008AFC98 __asm__("rdata_008AFC98");
extern NFS_COPY_READONLY Rdata_008AFCD4 rdata_008AFCD4 __asm__("rdata_008AFCD4");
extern NFS_COPY_READONLY Rdata_008AFCF0 rdata_008AFCF0 __asm__("rdata_008AFCF0");
extern NFS_COPY_READONLY Rdata_008AFD18 rdata_008AFD18 __asm__("rdata_008AFD18");
extern NFS_COPY_READONLY Rdata_008AFD64 rdata_008AFD64 __asm__("rdata_008AFD64");
extern NFS_COPY_READONLY Rdata_008AFDA0 rdata_008AFDA0 __asm__("rdata_008AFDA0");
extern NFS_COPY_READONLY Rdata_008AFDE8 rdata_008AFDE8 __asm__("rdata_008AFDE8");
extern NFS_COPY_READONLY Rdata_008AFE1C rdata_008AFE1C __asm__("rdata_008AFE1C");
extern NFS_COPY_READONLY Rdata_008AFE50 rdata_008AFE50 __asm__("rdata_008AFE50");
extern NFS_COPY_READONLY Rdata_008AFE88 rdata_008AFE88 __asm__("rdata_008AFE88");
extern NFS_COPY_READONLY Rdata_008AFF00 rdata_008AFF00 __asm__("rdata_008AFF00");
extern NFS_COPY_READONLY Rdata_008AFF40 rdata_008AFF40 __asm__("rdata_008AFF40");
extern NFS_COPY_READONLY Rdata_008AFF80 rdata_008AFF80 __asm__("rdata_008AFF80");
extern NFS_COPY_READONLY Rdata_008AFFA4 rdata_008AFFA4 __asm__("rdata_008AFFA4");
extern NFS_COPY_READONLY Rdata_008B0024 rdata_008B0024 __asm__("rdata_008B0024");
extern NFS_COPY_READONLY Rdata_008C814C rdata_008C814C __asm__("rdata_008C814C");
extern uint32_t bss_0091F148 __asm__("bss_0091F148");
extern uint8_t bss_0091F14C __asm__("bss_0091F14C");
extern uint8_t bss_0091F14D __asm__("bss_0091F14D");
extern Bss_0091F14E bss_0091F14E __asm__("bss_0091F14E");
extern uint8_t bss_0091F1D4 __asm__("bss_0091F1D4");
extern uint8_t bss_0091F1D5 __asm__("bss_0091F1D5");
extern Bss_0091F1D6 bss_0091F1D6 __asm__("bss_0091F1D6");
extern uint8_t bss_0091F1DC __asm__("bss_0091F1DC");
extern uint8_t bss_0091F1DD __asm__("bss_0091F1DD");
extern Bss_0091F1DE bss_0091F1DE __asm__("bss_0091F1DE");
extern uint32_t bss_0091F1EC __asm__("bss_0091F1EC");
extern uint32_t bss_009203C0 __asm__("bss_009203C0");
extern NfsPtr bss_00920464 __asm__("bss_00920464");
extern uint32_t bss_009258C8 __asm__("bss_009258C8");
extern uint32_t bss_00926014 __asm__("bss_00926014");
extern uint32_t bss_0093CC58 __asm__("bss_0093CC58");
extern uint32_t bss_0093D904 __asm__("bss_0093D904");

// The same objects as bytes, for NFS_AT: an address of the object and
// nothing said of its type, as the address was before it had a name.
// A file names an object one way or the other, never both: two
// declarations of one symbol are two objects to GCC.
namespace raw {
extern unsigned char rdata_00897A30[] __asm__("rdata_00897A30");
extern unsigned char rdata_008A7D20[] __asm__("rdata_008A7D20");
extern unsigned char rdata_008A7D30[] __asm__("rdata_008A7D30");
extern unsigned char rdata_008A7D3C[] __asm__("rdata_008A7D3C");
extern unsigned char rdata_008A8460[] __asm__("rdata_008A8460");
extern unsigned char rdata_008A8484[] __asm__("rdata_008A8484");
extern unsigned char rdata_008A84A4[] __asm__("rdata_008A84A4");
extern unsigned char rdata_008A84BC[] __asm__("rdata_008A84BC");
extern unsigned char rdata_008A84D4[] __asm__("rdata_008A84D4");
extern unsigned char rdata_008A84F0[] __asm__("rdata_008A84F0");
extern unsigned char rdata_008A8514[] __asm__("rdata_008A8514");
extern unsigned char rdata_008A8534[] __asm__("rdata_008A8534");
extern unsigned char rdata_008A8558[] __asm__("rdata_008A8558");
extern unsigned char rdata_008A8574[] __asm__("rdata_008A8574");
extern unsigned char rdata_008A858C[] __asm__("rdata_008A858C");
extern unsigned char rdata_008A85A4[] __asm__("rdata_008A85A4");
extern unsigned char rdata_008A85C0[] __asm__("rdata_008A85C0");
extern unsigned char rdata_008A8E20[] __asm__("rdata_008A8E20");
extern unsigned char rdata_008A8E34[] __asm__("rdata_008A8E34");
extern unsigned char rdata_008AB610[] __asm__("rdata_008AB610");
extern unsigned char rdata_008ADFE0[] __asm__("rdata_008ADFE0");
extern unsigned char rdata_008AFBB0[] __asm__("rdata_008AFBB0");
extern unsigned char rdata_008AFC10[] __asm__("rdata_008AFC10");
extern unsigned char rdata_008AFC58[] __asm__("rdata_008AFC58");
extern unsigned char rdata_008AFC98[] __asm__("rdata_008AFC98");
extern unsigned char rdata_008AFCD4[] __asm__("rdata_008AFCD4");
extern unsigned char rdata_008AFCF0[] __asm__("rdata_008AFCF0");
extern unsigned char rdata_008AFD18[] __asm__("rdata_008AFD18");
extern unsigned char rdata_008AFD64[] __asm__("rdata_008AFD64");
extern unsigned char rdata_008AFDA0[] __asm__("rdata_008AFDA0");
extern unsigned char rdata_008AFDE8[] __asm__("rdata_008AFDE8");
extern unsigned char rdata_008AFE1C[] __asm__("rdata_008AFE1C");
extern unsigned char rdata_008AFE50[] __asm__("rdata_008AFE50");
extern unsigned char rdata_008AFE88[] __asm__("rdata_008AFE88");
extern unsigned char rdata_008AFF00[] __asm__("rdata_008AFF00");
extern unsigned char rdata_008AFF40[] __asm__("rdata_008AFF40");
extern unsigned char rdata_008AFF80[] __asm__("rdata_008AFF80");
extern unsigned char rdata_008AFFA4[] __asm__("rdata_008AFFA4");
extern unsigned char rdata_008B0024[] __asm__("rdata_008B0024");
extern unsigned char rdata_008C814C[] __asm__("rdata_008C814C");
extern unsigned char bss_0091F148[] __asm__("bss_0091F148");
extern unsigned char bss_0091F14C[] __asm__("bss_0091F14C");
extern unsigned char bss_0091F14D[] __asm__("bss_0091F14D");
extern unsigned char bss_0091F14E[] __asm__("bss_0091F14E");
extern unsigned char bss_0091F1D4[] __asm__("bss_0091F1D4");
extern unsigned char bss_0091F1D5[] __asm__("bss_0091F1D5");
extern unsigned char bss_0091F1D6[] __asm__("bss_0091F1D6");
extern unsigned char bss_0091F1DC[] __asm__("bss_0091F1DC");
extern unsigned char bss_0091F1DD[] __asm__("bss_0091F1DD");
extern unsigned char bss_0091F1DE[] __asm__("bss_0091F1DE");
extern unsigned char bss_0091F1EC[] __asm__("bss_0091F1EC");
extern unsigned char bss_009203C0[] __asm__("bss_009203C0");
extern unsigned char bss_00920464[] __asm__("bss_00920464");
extern unsigned char bss_009258C8[] __asm__("bss_009258C8");
extern unsigned char bss_00926014[] __asm__("bss_00926014");
extern unsigned char bss_0093CC58[] __asm__("bss_0093CC58");
extern unsigned char bss_0093D904[] __asm__("bss_0093D904");
extern unsigned char rdata_008AC12C[] __asm__("rdata_008AC12C");
extern unsigned char rdata_008AC658[] __asm__("rdata_008AC658");
}  // namespace raw

// The original's address of each label: the label is the address.
namespace at {
inline constexpr unsigned rdata_00897A30 = 0x00897A30u;
inline constexpr unsigned rdata_008A7D20 = 0x008A7D20u;
inline constexpr unsigned rdata_008A7D30 = 0x008A7D30u;
inline constexpr unsigned rdata_008A7D3C = 0x008A7D3Cu;
inline constexpr unsigned rdata_008A8460 = 0x008A8460u;
inline constexpr unsigned rdata_008A8484 = 0x008A8484u;
inline constexpr unsigned rdata_008A84A4 = 0x008A84A4u;
inline constexpr unsigned rdata_008A84BC = 0x008A84BCu;
inline constexpr unsigned rdata_008A84D4 = 0x008A84D4u;
inline constexpr unsigned rdata_008A84F0 = 0x008A84F0u;
inline constexpr unsigned rdata_008A8514 = 0x008A8514u;
inline constexpr unsigned rdata_008A8534 = 0x008A8534u;
inline constexpr unsigned rdata_008A8558 = 0x008A8558u;
inline constexpr unsigned rdata_008A8574 = 0x008A8574u;
inline constexpr unsigned rdata_008A858C = 0x008A858Cu;
inline constexpr unsigned rdata_008A85A4 = 0x008A85A4u;
inline constexpr unsigned rdata_008A85C0 = 0x008A85C0u;
inline constexpr unsigned rdata_008A8E20 = 0x008A8E20u;
inline constexpr unsigned rdata_008A8E34 = 0x008A8E34u;
inline constexpr unsigned rdata_008AB610 = 0x008AB610u;
inline constexpr unsigned rdata_008ADFE0 = 0x008ADFE0u;
inline constexpr unsigned rdata_008AFBB0 = 0x008AFBB0u;
inline constexpr unsigned rdata_008AFC10 = 0x008AFC10u;
inline constexpr unsigned rdata_008AFC58 = 0x008AFC58u;
inline constexpr unsigned rdata_008AFC98 = 0x008AFC98u;
inline constexpr unsigned rdata_008AFCD4 = 0x008AFCD4u;
inline constexpr unsigned rdata_008AFCF0 = 0x008AFCF0u;
inline constexpr unsigned rdata_008AFD18 = 0x008AFD18u;
inline constexpr unsigned rdata_008AFD64 = 0x008AFD64u;
inline constexpr unsigned rdata_008AFDA0 = 0x008AFDA0u;
inline constexpr unsigned rdata_008AFDE8 = 0x008AFDE8u;
inline constexpr unsigned rdata_008AFE1C = 0x008AFE1Cu;
inline constexpr unsigned rdata_008AFE50 = 0x008AFE50u;
inline constexpr unsigned rdata_008AFE88 = 0x008AFE88u;
inline constexpr unsigned rdata_008AFF00 = 0x008AFF00u;
inline constexpr unsigned rdata_008AFF40 = 0x008AFF40u;
inline constexpr unsigned rdata_008AFF80 = 0x008AFF80u;
inline constexpr unsigned rdata_008AFFA4 = 0x008AFFA4u;
inline constexpr unsigned rdata_008B0024 = 0x008B0024u;
inline constexpr unsigned rdata_008C814C = 0x008C814Cu;
inline constexpr unsigned bss_0091F148 = 0x0091F148u;
inline constexpr unsigned bss_0091F14C = 0x0091F14Cu;
inline constexpr unsigned bss_0091F14D = 0x0091F14Du;
inline constexpr unsigned bss_0091F14E = 0x0091F14Eu;
inline constexpr unsigned bss_0091F1D4 = 0x0091F1D4u;
inline constexpr unsigned bss_0091F1D5 = 0x0091F1D5u;
inline constexpr unsigned bss_0091F1D6 = 0x0091F1D6u;
inline constexpr unsigned bss_0091F1DC = 0x0091F1DCu;
inline constexpr unsigned bss_0091F1DD = 0x0091F1DDu;
inline constexpr unsigned bss_0091F1DE = 0x0091F1DEu;
inline constexpr unsigned bss_0091F1EC = 0x0091F1ECu;
inline constexpr unsigned bss_009203C0 = 0x009203C0u;
inline constexpr unsigned bss_00920464 = 0x00920464u;
inline constexpr unsigned bss_009258C8 = 0x009258C8u;
inline constexpr unsigned bss_00926014 = 0x00926014u;
inline constexpr unsigned bss_0093CC34 = 0x0093CC34u;
inline constexpr unsigned bss_0093CC38 = 0x0093CC38u;
inline constexpr unsigned bss_0093CC58 = 0x0093CC58u;
inline constexpr unsigned bss_0093D904 = 0x0093D904u;
inline constexpr unsigned bss_00982904 = 0x00982904u;
inline constexpr unsigned bss_00982908 = 0x00982908u;
inline constexpr unsigned rdata_008AC12C = 0x008AC12Cu;
inline constexpr unsigned rdata_008AC658 = 0x008AC658u;
}  // namespace at

}  // namespace nfs::copy
