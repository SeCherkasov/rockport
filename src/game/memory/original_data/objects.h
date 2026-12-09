// The objects of the copy of the original's data owned by `memory`, by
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
struct __attribute__((packed)) Bss_0090E64C {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_0090E678 {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_0090E688 {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_00911008 {
    uint8_t unk_00;
    uint8_t unk_01[7];
};
struct __attribute__((packed)) Bss_00925EF8 {
    char text[64];
};
using Data_008ED394 = NfsPtr[2];
struct __attribute__((packed)) Data_008ED3A5 {
    uint16_t unk_00;
    uint8_t unk_02;
};
struct __attribute__((packed)) Group_008ED3A4 {
    uint8_t data_008ED3A4;
    Data_008ED3A5 data_008ED3A5;
};
struct __attribute__((packed)) Data_008ED3AC {
    uint32_t unk_00;
    uint32_t unk_04;
};
struct __attribute__((packed)) Data_0090DE50_00 {
    uint32_t unk_00[3];
};
struct __attribute__((packed)) Data_0090DE50 {
    Data_0090DE50_00 field_00[15];
    uint32_t unk_B4;
};
using Data_0090DF20 = uint32_t[12];
struct __attribute__((packed)) Data_0090DFF0 {
    uint32_t unk_00;
    uint32_t unk_04;
    uint32_t unk_08;
    uint32_t unk_0C;
};
struct __attribute__((packed)) Rdata_008941BC {
    char field_00[9];
    uint8_t unk_09[3];
};
using Rdata_008941D0 = char[8];
using Rdata_008941D8 = char[8];
using Rdata_008941E0 = char[8];
using Rdata_008941E8 = char[8];
struct __attribute__((packed)) Rdata_00894284 {
    char field_00[26];
    uint8_t unk_1A[2];
};
using Rdata_008942A0 = char[20];
struct __attribute__((packed)) Rdata_008942B4 {
    char field_00[14];
    uint8_t unk_0E[6];
};
using Rdata_008942F0 = NfsCodePtr[5];
struct __attribute__((packed)) Rdata_00894308 {
    char field_00[31];
    uint8_t unk_1F[1];
};
struct __attribute__((packed)) Rdata_00894328 {
    char field_00[49];
    uint8_t unk_31[3];
};
struct __attribute__((packed)) Rdata_0089435C {
    char field_00[59];
    uint8_t unk_3B[1];
};
struct __attribute__((packed)) Rdata_00894398 {
    char field_00[59];
    uint8_t unk_3B[1];
};
struct __attribute__((packed)) Rdata_008943D4 {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_00894468 {
    char field_00[10];
    uint8_t unk_0A[2];
};
using Rdata_008944C8 = char[96];
using Rdata_00894558 = char[16];
struct __attribute__((packed)) Rdata_00894568 {
    char field_00[16];
    uint32_t unk_10[3];
};
struct __attribute__((packed)) Rdata_008A3534 {
    char field_00[23];
    uint8_t unk_17[1];
};
struct __attribute__((packed)) Rdata_008A8A04 {
    char field_00[10];
    uint8_t unk_0A[2];
};
extern NFS_COPY_READONLY Rdata_008941BC rdata_008941BC __asm__("rdata_008941BC");
extern NFS_COPY_READONLY Rdata_008941D0 rdata_008941D0 __asm__("rdata_008941D0");
extern NFS_COPY_READONLY Rdata_008941D8 rdata_008941D8 __asm__("rdata_008941D8");
extern NFS_COPY_READONLY Rdata_008941E0 rdata_008941E0 __asm__("rdata_008941E0");
extern NFS_COPY_READONLY Rdata_008941E8 rdata_008941E8 __asm__("rdata_008941E8");
extern NFS_COPY_READONLY Rdata_00894284 rdata_00894284 __asm__("rdata_00894284");
extern NFS_COPY_READONLY Rdata_008942A0 rdata_008942A0 __asm__("rdata_008942A0");
extern NFS_COPY_READONLY Rdata_008942B4 rdata_008942B4 __asm__("rdata_008942B4");
extern NFS_COPY_READONLY NfsDouble rdata_008942C8 __asm__("rdata_008942C8");
extern NFS_COPY_READONLY NfsDouble rdata_008942D0 __asm__("rdata_008942D0");
extern NFS_COPY_READONLY Rdata_008942F0 rdata_008942F0 __asm__("rdata_008942F0");
extern NFS_COPY_READONLY Rdata_00894308 rdata_00894308 __asm__("rdata_00894308");
extern NFS_COPY_READONLY Rdata_00894328 rdata_00894328 __asm__("rdata_00894328");
extern NFS_COPY_READONLY Rdata_0089435C rdata_0089435C __asm__("rdata_0089435C");
extern NFS_COPY_READONLY Rdata_00894398 rdata_00894398 __asm__("rdata_00894398");
extern NFS_COPY_READONLY Rdata_008943D4 rdata_008943D4 __asm__("rdata_008943D4");
extern NFS_COPY_READONLY Rdata_00894468 rdata_00894468 __asm__("rdata_00894468");
extern NFS_COPY_READONLY Rdata_008944C8 rdata_008944C8 __asm__("rdata_008944C8");
extern NFS_COPY_READONLY Rdata_00894558 rdata_00894558 __asm__("rdata_00894558");
extern NFS_COPY_READONLY Rdata_00894568 rdata_00894568 __asm__("rdata_00894568");
extern NFS_COPY_READONLY Rdata_008A3534 rdata_008A3534 __asm__("rdata_008A3534");
extern NFS_COPY_READONLY Rdata_008A8A04 rdata_008A8A04 __asm__("rdata_008A8A04");
extern NfsPtr data_008ED38C __asm__("data_008ED38C");
extern NfsPtr data_008ED390 __asm__("data_008ED390");
extern Data_008ED394 data_008ED394 __asm__("data_008ED394");
extern NfsPtr data_008ED39C __asm__("data_008ED39C");
extern NfsPtr data_008ED3A0 __asm__("data_008ED3A0");
extern uint8_t data_008ED3A4 __asm__("data_008ED3A4");
extern Data_008ED3A5 data_008ED3A5 __asm__("data_008ED3A5");
extern uint32_t data_008ED3A8 __asm__("data_008ED3A8");
extern Data_008ED3AC data_008ED3AC __asm__("data_008ED3AC");
extern uint32_t data_008ED3B4 __asm__("data_008ED3B4");
extern uint32_t data_0090DE4C __asm__("data_0090DE4C");
extern Data_0090DE50 data_0090DE50 __asm__("data_0090DE50");
extern NfsPtr data_0090DF10 __asm__("data_0090DF10");
extern uint32_t data_0090DF14 __asm__("data_0090DF14");
extern uint32_t data_0090DF18 __asm__("data_0090DF18");
extern uint32_t data_0090DF1C __asm__("data_0090DF1C");
extern Data_0090DF20 data_0090DF20 __asm__("data_0090DF20");
extern Data_0090DFF0 data_0090DFF0 __asm__("data_0090DFF0");
extern uint32_t bss_0090E640 __asm__("bss_0090E640");
extern uint32_t bss_0090E644 __asm__("bss_0090E644");
extern NfsPtr bss_0090E648 __asm__("bss_0090E648");
extern Bss_0090E64C bss_0090E64C __asm__("bss_0090E64C");
extern uint32_t bss_0090E660 __asm__("bss_0090E660");
extern uint32_t bss_0090E670 __asm__("bss_0090E670");
extern Bss_0090E678 bss_0090E678 __asm__("bss_0090E678");
extern uint32_t bss_0090E680 __asm__("bss_0090E680");
extern uint32_t bss_0090E684 __asm__("bss_0090E684");
extern Bss_0090E688 bss_0090E688 __asm__("bss_0090E688");
extern Bss_00911008 bss_00911008 __asm__("bss_00911008");
extern uint32_t bss_0091DFBC __asm__("bss_0091DFBC");
extern uint32_t bss_0091DFC0 __asm__("bss_0091DFC0");
extern Bss_00925EF8 bss_00925EF8 __asm__("bss_00925EF8");

// The same objects as bytes, for NFS_AT: an address of the object and
// nothing said of its type, as the address was before it had a name.
// A file names an object one way or the other, never both: two
// declarations of one symbol are two objects to GCC.
namespace raw {
extern unsigned char rdata_008941BC[] __asm__("rdata_008941BC");
extern unsigned char rdata_008941D0[] __asm__("rdata_008941D0");
extern unsigned char rdata_008941D8[] __asm__("rdata_008941D8");
extern unsigned char rdata_008941E0[] __asm__("rdata_008941E0");
extern unsigned char rdata_008941E8[] __asm__("rdata_008941E8");
extern unsigned char rdata_00894284[] __asm__("rdata_00894284");
extern unsigned char rdata_008942A0[] __asm__("rdata_008942A0");
extern unsigned char rdata_008942B4[] __asm__("rdata_008942B4");
extern unsigned char rdata_008942C8[] __asm__("rdata_008942C8");
extern unsigned char rdata_008942D0[] __asm__("rdata_008942D0");
extern unsigned char rdata_008942F0[] __asm__("rdata_008942F0");
extern unsigned char rdata_00894308[] __asm__("rdata_00894308");
extern unsigned char rdata_00894328[] __asm__("rdata_00894328");
extern unsigned char rdata_0089435C[] __asm__("rdata_0089435C");
extern unsigned char rdata_00894398[] __asm__("rdata_00894398");
extern unsigned char rdata_008943D4[] __asm__("rdata_008943D4");
extern unsigned char rdata_00894468[] __asm__("rdata_00894468");
extern unsigned char rdata_008944C8[] __asm__("rdata_008944C8");
extern unsigned char rdata_00894558[] __asm__("rdata_00894558");
extern unsigned char rdata_00894568[] __asm__("rdata_00894568");
extern unsigned char rdata_008A3534[] __asm__("rdata_008A3534");
extern unsigned char rdata_008A8A04[] __asm__("rdata_008A8A04");
extern unsigned char data_008ED38C[] __asm__("data_008ED38C");
extern unsigned char data_008ED390[] __asm__("data_008ED390");
extern unsigned char data_008ED394[] __asm__("data_008ED394");
extern unsigned char data_008ED39C[] __asm__("data_008ED39C");
extern unsigned char data_008ED3A0[] __asm__("data_008ED3A0");
extern unsigned char data_008ED3A4[] __asm__("data_008ED3A4");
extern unsigned char data_008ED3A5[] __asm__("data_008ED3A5");
extern unsigned char data_008ED3A8[] __asm__("data_008ED3A8");
extern unsigned char data_008ED3AC[] __asm__("data_008ED3AC");
extern unsigned char data_008ED3B4[] __asm__("data_008ED3B4");
extern unsigned char data_0090DE4C[] __asm__("data_0090DE4C");
extern unsigned char data_0090DE50[] __asm__("data_0090DE50");
extern unsigned char data_0090DF10[] __asm__("data_0090DF10");
extern unsigned char data_0090DF14[] __asm__("data_0090DF14");
extern unsigned char data_0090DF18[] __asm__("data_0090DF18");
extern unsigned char data_0090DF1C[] __asm__("data_0090DF1C");
extern unsigned char data_0090DF20[] __asm__("data_0090DF20");
extern unsigned char data_0090DFF0[] __asm__("data_0090DFF0");
extern unsigned char bss_0090E640[] __asm__("bss_0090E640");
extern unsigned char bss_0090E644[] __asm__("bss_0090E644");
extern unsigned char bss_0090E648[] __asm__("bss_0090E648");
extern unsigned char bss_0090E64C[] __asm__("bss_0090E64C");
extern unsigned char bss_0090E660[] __asm__("bss_0090E660");
extern unsigned char bss_0090E670[] __asm__("bss_0090E670");
extern unsigned char bss_0090E678[] __asm__("bss_0090E678");
extern unsigned char bss_0090E680[] __asm__("bss_0090E680");
extern unsigned char bss_0090E684[] __asm__("bss_0090E684");
extern unsigned char bss_0090E688[] __asm__("bss_0090E688");
extern unsigned char bss_00911008[] __asm__("bss_00911008");
extern unsigned char bss_0091DFBC[] __asm__("bss_0091DFBC");
extern unsigned char bss_0091DFC0[] __asm__("bss_0091DFC0");
extern unsigned char bss_00925EF8[] __asm__("bss_00925EF8");
}  // namespace raw

// The original's address of each label: the label is the address.
namespace at {
inline constexpr unsigned rdata_008941BC = 0x008941BCu;
inline constexpr unsigned rdata_008941D0 = 0x008941D0u;
inline constexpr unsigned rdata_008941D8 = 0x008941D8u;
inline constexpr unsigned rdata_008941E0 = 0x008941E0u;
inline constexpr unsigned rdata_008941E8 = 0x008941E8u;
inline constexpr unsigned rdata_00894284 = 0x00894284u;
inline constexpr unsigned rdata_008942A0 = 0x008942A0u;
inline constexpr unsigned rdata_008942B4 = 0x008942B4u;
inline constexpr unsigned rdata_008942C8 = 0x008942C8u;
inline constexpr unsigned rdata_008942D0 = 0x008942D0u;
inline constexpr unsigned rdata_008942F0 = 0x008942F0u;
inline constexpr unsigned rdata_00894308 = 0x00894308u;
inline constexpr unsigned rdata_00894328 = 0x00894328u;
inline constexpr unsigned rdata_0089435C = 0x0089435Cu;
inline constexpr unsigned rdata_00894398 = 0x00894398u;
inline constexpr unsigned rdata_008943D4 = 0x008943D4u;
inline constexpr unsigned rdata_00894468 = 0x00894468u;
inline constexpr unsigned rdata_008944C8 = 0x008944C8u;
inline constexpr unsigned rdata_00894558 = 0x00894558u;
inline constexpr unsigned rdata_00894568 = 0x00894568u;
inline constexpr unsigned rdata_008A3534 = 0x008A3534u;
inline constexpr unsigned rdata_008A8A04 = 0x008A8A04u;
inline constexpr unsigned data_008ED38C = 0x008ED38Cu;
inline constexpr unsigned data_008ED390 = 0x008ED390u;
inline constexpr unsigned data_008ED394 = 0x008ED394u;
inline constexpr unsigned data_008ED39C = 0x008ED39Cu;
inline constexpr unsigned data_008ED3A0 = 0x008ED3A0u;
inline constexpr unsigned data_008ED3A4 = 0x008ED3A4u;
inline constexpr unsigned data_008ED3A5 = 0x008ED3A5u;
inline constexpr unsigned data_008ED3A8 = 0x008ED3A8u;
inline constexpr unsigned data_008ED3AC = 0x008ED3ACu;
inline constexpr unsigned data_008ED3B4 = 0x008ED3B4u;
inline constexpr unsigned data_0090DE4C = 0x0090DE4Cu;
inline constexpr unsigned data_0090DE50 = 0x0090DE50u;
inline constexpr unsigned data_0090DF10 = 0x0090DF10u;
inline constexpr unsigned data_0090DF14 = 0x0090DF14u;
inline constexpr unsigned data_0090DF18 = 0x0090DF18u;
inline constexpr unsigned data_0090DF1C = 0x0090DF1Cu;
inline constexpr unsigned data_0090DF20 = 0x0090DF20u;
inline constexpr unsigned data_0090DFF0 = 0x0090DFF0u;
inline constexpr unsigned bss_0090E640 = 0x0090E640u;
inline constexpr unsigned bss_0090E644 = 0x0090E644u;
inline constexpr unsigned bss_0090E648 = 0x0090E648u;
inline constexpr unsigned bss_0090E64C = 0x0090E64Cu;
inline constexpr unsigned bss_0090E660 = 0x0090E660u;
inline constexpr unsigned bss_0090E670 = 0x0090E670u;
inline constexpr unsigned bss_0090E678 = 0x0090E678u;
inline constexpr unsigned bss_0090E680 = 0x0090E680u;
inline constexpr unsigned bss_0090E684 = 0x0090E684u;
inline constexpr unsigned bss_0090E688 = 0x0090E688u;
inline constexpr unsigned bss_00911008 = 0x00911008u;
inline constexpr unsigned bss_0091DFBC = 0x0091DFBCu;
inline constexpr unsigned bss_0091DFC0 = 0x0091DFC0u;
inline constexpr unsigned bss_00925EF8 = 0x00925EF8u;
}  // namespace at

}  // namespace nfs::copy
