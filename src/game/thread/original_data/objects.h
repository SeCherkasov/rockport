// The objects of the copy of the original's data owned by `thread`, by
// name: one `extern` declaration per label, of the type its definition has
// in bss.cpp, data.cpp, rdata.cpp, in `nfs::copy`. Code names an object
// here instead of its address in the original: `::nfs::copy::data_008EB1A8`
// for the whole object read with its own type, `NFS_AT(data_008EB290, 0x14)`
// for its address plus an offset (core/original.h). The definitions include
// this header, so a declaration that drifts from its definition does not
// compile. Written by scratchpad/item3/gen_copy.py.
#pragma once

#include "core/original_data/copy.h"
#include "platform/win32/original_data/objects.h"

namespace nfs::copy {
struct __attribute__((packed)) Data_00906244 {
    NfsCodePtr field_00;
    uint8_t unk_04[8];
};
struct __attribute__((packed)) Data_0090682C {
    uint32_t field_00;
    uint32_t unk_04[2];
};
struct __attribute__((packed)) Rdata_008C1EE8 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008C1EF0 {
    char field_00[47];
    uint8_t unk_2F[1];
};
struct __attribute__((packed)) Rdata_008C1F20 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_008C1F30 {
    char field_00[13];
    uint8_t unk_0D[3];
};
using Rdata_008C1F50 = char[8];
struct __attribute__((packed)) Rdata_008C1F58 {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_008C1F60 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008C1F68 {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_008C1F74 {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_008C1F80 {
    char field_00[11];
    uint8_t unk_0B[1];
};
using Rdata_008C1F8C = char[12];
struct __attribute__((packed)) Rdata_008C7AF0 {
    char field_00[11];
    uint8_t unk_0B[5];
    uint32_t unk_10;
    NfsCodePtr field_14[2];
};
extern NFS_COPY_READONLY Rdata_008C1EE8 rdata_008C1EE8 __asm__("rdata_008C1EE8");
extern NFS_COPY_READONLY Rdata_008C1EF0 rdata_008C1EF0 __asm__("rdata_008C1EF0");
extern NFS_COPY_READONLY Rdata_008C1F20 rdata_008C1F20 __asm__("rdata_008C1F20");
extern NFS_COPY_READONLY Rdata_008C1F30 rdata_008C1F30 __asm__("rdata_008C1F30");
extern NFS_COPY_READONLY Rdata_008C1F50 rdata_008C1F50 __asm__("rdata_008C1F50");
extern NFS_COPY_READONLY Rdata_008C1F58 rdata_008C1F58 __asm__("rdata_008C1F58");
extern NFS_COPY_READONLY Rdata_008C1F60 rdata_008C1F60 __asm__("rdata_008C1F60");
extern NFS_COPY_READONLY Rdata_008C1F68 rdata_008C1F68 __asm__("rdata_008C1F68");
extern NFS_COPY_READONLY Rdata_008C1F74 rdata_008C1F74 __asm__("rdata_008C1F74");
extern NFS_COPY_READONLY Rdata_008C1F80 rdata_008C1F80 __asm__("rdata_008C1F80");
extern NFS_COPY_READONLY Rdata_008C1F8C rdata_008C1F8C __asm__("rdata_008C1F8C");
extern NFS_COPY_READONLY Rdata_008C7AF0 rdata_008C7AF0 __asm__("rdata_008C7AF0");
extern NfsCodePtr data_00906240 __asm__("data_00906240");
extern Data_00906244 data_00906244 __asm__("data_00906244");
extern Data_0090682C data_0090682C __asm__("data_0090682C");
extern NfsCodePtr data_009076BC __asm__("data_009076BC");
extern NfsCodePtr bss_009BAC08 __asm__("bss_009BAC08");
extern NfsCodePtr bss_009BAC0C __asm__("bss_009BAC0C");
extern uint32_t bss_009C31B0 __asm__("bss_009C31B0");
extern uint32_t bss_009C31B4 __asm__("bss_009C31B4");
extern uint32_t bss_009C3618 __asm__("bss_009C3618");
extern uint32_t bss_009C361C __asm__("bss_009C361C");

// The same objects as bytes, for NFS_AT: an address of the object and
// nothing said of its type, as the address was before it had a name.
// A file names an object one way or the other, never both: two
// declarations of one symbol are two objects to GCC.
namespace raw {
extern unsigned char rdata_008C1EE8[] __asm__("rdata_008C1EE8");
extern unsigned char rdata_008C1EF0[] __asm__("rdata_008C1EF0");
extern unsigned char rdata_008C1F20[] __asm__("rdata_008C1F20");
extern unsigned char rdata_008C1F30[] __asm__("rdata_008C1F30");
extern unsigned char rdata_008C1F50[] __asm__("rdata_008C1F50");
extern unsigned char rdata_008C1F58[] __asm__("rdata_008C1F58");
extern unsigned char rdata_008C1F60[] __asm__("rdata_008C1F60");
extern unsigned char rdata_008C1F68[] __asm__("rdata_008C1F68");
extern unsigned char rdata_008C1F74[] __asm__("rdata_008C1F74");
extern unsigned char rdata_008C1F80[] __asm__("rdata_008C1F80");
extern unsigned char rdata_008C1F8C[] __asm__("rdata_008C1F8C");
extern unsigned char rdata_008C7AF0[] __asm__("rdata_008C7AF0");
extern unsigned char data_00906240[] __asm__("data_00906240");
extern unsigned char data_00906244[] __asm__("data_00906244");
extern unsigned char data_0090682C[] __asm__("data_0090682C");
extern unsigned char data_009076BC[] __asm__("data_009076BC");
extern unsigned char bss_009BAC08[] __asm__("bss_009BAC08");
extern unsigned char bss_009BAC0C[] __asm__("bss_009BAC0C");
extern unsigned char bss_009C31B0[] __asm__("bss_009C31B0");
extern unsigned char bss_009C31B4[] __asm__("bss_009C31B4");
extern unsigned char bss_009C3618[] __asm__("bss_009C3618");
extern unsigned char bss_009C361C[] __asm__("bss_009C361C");
}  // namespace raw

// The original's address of each label: the label is the address.
namespace at {
inline constexpr unsigned rdata_008C1EE8 = 0x008C1EE8u;
inline constexpr unsigned rdata_008C1EF0 = 0x008C1EF0u;
inline constexpr unsigned rdata_008C1F20 = 0x008C1F20u;
inline constexpr unsigned rdata_008C1F30 = 0x008C1F30u;
inline constexpr unsigned rdata_008C1F50 = 0x008C1F50u;
inline constexpr unsigned rdata_008C1F58 = 0x008C1F58u;
inline constexpr unsigned rdata_008C1F60 = 0x008C1F60u;
inline constexpr unsigned rdata_008C1F68 = 0x008C1F68u;
inline constexpr unsigned rdata_008C1F74 = 0x008C1F74u;
inline constexpr unsigned rdata_008C1F80 = 0x008C1F80u;
inline constexpr unsigned rdata_008C1F8C = 0x008C1F8Cu;
inline constexpr unsigned rdata_008C7AF0 = 0x008C7AF0u;
inline constexpr unsigned data_00906240 = 0x00906240u;
inline constexpr unsigned data_00906244 = 0x00906244u;
inline constexpr unsigned data_0090682C = 0x0090682Cu;
inline constexpr unsigned data_009076BC = 0x009076BCu;
inline constexpr unsigned bss_009BAC08 = 0x009BAC08u;
inline constexpr unsigned bss_009BAC0C = 0x009BAC0Cu;
inline constexpr unsigned bss_009C31B0 = 0x009C31B0u;
inline constexpr unsigned bss_009C31B4 = 0x009C31B4u;
inline constexpr unsigned bss_009C3618 = 0x009C3618u;
inline constexpr unsigned bss_009C361C = 0x009C361Cu;
}  // namespace at

}  // namespace nfs::copy
