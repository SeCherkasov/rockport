// The objects of the copy of the original's data owned by `expr`, by
// name: one `extern` declaration per label, of the type its definition has
// in bss.cpp, rdata.cpp, in `nfs::copy`. Code names an object
// here instead of its address in the original: `::nfs::copy::data_008EB1A8`
// for the whole object read with its own type, `NFS_AT(data_008EB290, 0x14)`
// for its address plus an offset (core/original.h). The definitions include
// this header, so a declaration that drifts from its definition does not
// compile. Written by scratchpad/item3/gen_copy.py.
#pragma once

#include "core/original_data/copy.h"

namespace nfs::copy {
struct __attribute__((packed)) Group_0091DD98 {
    uint8_t bss_0091DD98;
    uint8_t reserved_01[19];  // Keep the copied span before the next BSS object.
};
static_assert(sizeof(Group_0091DD98) == 20);
struct __attribute__((packed)) Bss_0091DDF0 {
    NfsPtr field_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_0091DDF8 {
    uint32_t unk_00;
    NfsPtr field_04;
    uint32_t unk_08;
    uint32_t unk_0C;
};
struct __attribute__((packed)) Bss_0091DE08 {
    uint32_t unk_00;
    NfsPtr field_04;
    uint32_t unk_08;
    uint32_t unk_0C;
};
struct __attribute__((packed)) Bss_0091DE18 {
    uint32_t unk_00;
    NfsPtr field_04;
    uint32_t unk_08;
    uint32_t unk_0C;
    uint8_t unk_10[4];
};
struct __attribute__((packed)) Bss_0091DE30 {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
using Rdata_008A3560 = char[8];
struct __attribute__((packed)) Rdata_008A3568 {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_008A3570 {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_008A3578 {
    char field_00[6];
    uint8_t unk_06[2];
    uint32_t unk_08;
};
struct __attribute__((packed)) Rdata_008A3584 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008A358C {
    char field_00[5];
    uint8_t unk_05[3];
    uint32_t unk_08;
    uint32_t unk_0C;
};
struct __attribute__((packed)) Rdata_008A359C {
    char field_00[6];
    uint8_t unk_06[2];
    uint32_t unk_08;
    uint32_t unk_0C;
};
struct __attribute__((packed)) Rdata_008A35AC {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008A35B4 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008A35BC {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008A35C4 {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_008A35CC {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008A35D4 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008A35DC {
    char field_00[5];
    uint8_t unk_05[3];
    uint32_t unk_08;
    uint32_t unk_0C;
    uint32_t unk_10;
    uint32_t unk_14[5];
    uint8_t unk_28[28];
    uint32_t unk_44;
};
extern NFS_COPY_READONLY Rdata_008A3560 rdata_008A3560 __asm__("rdata_008A3560");
extern NFS_COPY_READONLY Rdata_008A3568 rdata_008A3568 __asm__("rdata_008A3568");
extern NFS_COPY_READONLY Rdata_008A3570 rdata_008A3570 __asm__("rdata_008A3570");
extern NFS_COPY_READONLY Rdata_008A3578 rdata_008A3578 __asm__("rdata_008A3578");
extern NFS_COPY_READONLY Rdata_008A3584 rdata_008A3584 __asm__("rdata_008A3584");
extern NFS_COPY_READONLY Rdata_008A358C rdata_008A358C __asm__("rdata_008A358C");
extern NFS_COPY_READONLY Rdata_008A359C rdata_008A359C __asm__("rdata_008A359C");
extern NFS_COPY_READONLY Rdata_008A35AC rdata_008A35AC __asm__("rdata_008A35AC");
extern NFS_COPY_READONLY Rdata_008A35B4 rdata_008A35B4 __asm__("rdata_008A35B4");
extern NFS_COPY_READONLY Rdata_008A35BC rdata_008A35BC __asm__("rdata_008A35BC");
extern NFS_COPY_READONLY Rdata_008A35C4 rdata_008A35C4 __asm__("rdata_008A35C4");
extern NFS_COPY_READONLY Rdata_008A35CC rdata_008A35CC __asm__("rdata_008A35CC");
extern NFS_COPY_READONLY Rdata_008A35D4 rdata_008A35D4 __asm__("rdata_008A35D4");
extern NFS_COPY_READONLY Rdata_008A35DC rdata_008A35DC __asm__("rdata_008A35DC");
extern uint8_t bss_0091DD98 __asm__("bss_0091DD98");

// The same objects as bytes, for NFS_AT: an address of the object and
// nothing said of its type, as the address was before it had a name.
// A file names an object one way or the other, never both: two
// declarations of one symbol are two objects to GCC.
namespace raw {
extern unsigned char rdata_008A3560[] __asm__("rdata_008A3560");
extern unsigned char rdata_008A3568[] __asm__("rdata_008A3568");
extern unsigned char rdata_008A3570[] __asm__("rdata_008A3570");
extern unsigned char rdata_008A3578[] __asm__("rdata_008A3578");
extern unsigned char rdata_008A3584[] __asm__("rdata_008A3584");
extern unsigned char rdata_008A358C[] __asm__("rdata_008A358C");
extern unsigned char rdata_008A359C[] __asm__("rdata_008A359C");
extern unsigned char rdata_008A35AC[] __asm__("rdata_008A35AC");
extern unsigned char rdata_008A35B4[] __asm__("rdata_008A35B4");
extern unsigned char rdata_008A35BC[] __asm__("rdata_008A35BC");
extern unsigned char rdata_008A35C4[] __asm__("rdata_008A35C4");
extern unsigned char rdata_008A35CC[] __asm__("rdata_008A35CC");
extern unsigned char rdata_008A35D4[] __asm__("rdata_008A35D4");
extern unsigned char rdata_008A35DC[] __asm__("rdata_008A35DC");
extern unsigned char bss_0091DD98[] __asm__("bss_0091DD98");
}  // namespace raw

// The original's address of each label: the label is the address.
namespace at {
inline constexpr unsigned rdata_008A3560 = 0x008A3560u;
inline constexpr unsigned rdata_008A3568 = 0x008A3568u;
inline constexpr unsigned rdata_008A3570 = 0x008A3570u;
inline constexpr unsigned rdata_008A3578 = 0x008A3578u;
inline constexpr unsigned rdata_008A3584 = 0x008A3584u;
inline constexpr unsigned rdata_008A358C = 0x008A358Cu;
inline constexpr unsigned rdata_008A359C = 0x008A359Cu;
inline constexpr unsigned rdata_008A35AC = 0x008A35ACu;
inline constexpr unsigned rdata_008A35B4 = 0x008A35B4u;
inline constexpr unsigned rdata_008A35BC = 0x008A35BCu;
inline constexpr unsigned rdata_008A35C4 = 0x008A35C4u;
inline constexpr unsigned rdata_008A35CC = 0x008A35CCu;
inline constexpr unsigned rdata_008A35D4 = 0x008A35D4u;
inline constexpr unsigned rdata_008A35DC = 0x008A35DCu;
inline constexpr unsigned bss_0091DD98 = 0x0091DD98u;
}  // namespace at

}  // namespace nfs::copy
