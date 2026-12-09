// The objects of the copy of the original's data owned by `stl`, by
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
struct __attribute__((packed)) Rdata_0089290C {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_008B25C4 {
    char field_00[18];
    uint8_t unk_12[2];
};
struct __attribute__((packed)) Rdata_008C9C44 {
    uint8_t unk_00[4];
    NfsPtr field_04;
    uint32_t unk_08[4];
    NfsCodePtr field_18;
    uint8_t unk_1C[4];
    NfsPtr field_20;
    uint32_t unk_24[4];
    NfsCodePtr field_34;
    uint8_t unk_38[4];
    NfsPtr field_3C;
    uint32_t unk_40[4];
    NfsCodePtr field_50;
    uint32_t unk_54;
    NfsPtr field_58[3];
    uint32_t unk_64;
    NfsCodePtr field_68;
    uint8_t unk_6C[4];
    NfsPtr field_70;
};
struct __attribute__((packed)) Group_008C9C00 {
    uint8_t removed_00[4];  // с 0x008C9C00: снято 68 байт (removed.txt)
    Rdata_008C9C44 rdata_008C9C44;
};
struct __attribute__((packed)) Rdata_008C9F4C {
    uint8_t unk_00[4];
    NfsPtr field_04;
    uint32_t unk_08[4];
    NfsCodePtr field_18;
    uint32_t unk_1C;
    NfsPtr field_20[3];
    uint32_t unk_2C;
    NfsCodePtr field_30;
    uint8_t unk_34[4];
    NfsPtr field_38;
};
struct __attribute__((packed)) Group_008C9EC8 {
    uint8_t removed_00[4];  // с 0x008C9EC8: снято 132 байт (removed.txt)
    Rdata_008C9F4C rdata_008C9F4C;
};
struct __attribute__((packed)) Group_008C9F88 {
    uint8_t removed_00[8];  // с 0x008C9F88: снято 8360 байт (removed.txt)
};
extern NFS_COPY_READONLY Rdata_0089290C rdata_0089290C __asm__("rdata_0089290C");
extern NFS_COPY_READONLY Rdata_008B25C4 rdata_008B25C4 __asm__("rdata_008B25C4");
extern NFS_COPY_READONLY Rdata_008C9C44 rdata_008C9C44 __asm__("rdata_008C9C44");
extern NFS_COPY_READONLY Rdata_008C9F4C rdata_008C9F4C __asm__("rdata_008C9F4C");

// The same objects as bytes, for NFS_AT: an address of the object and
// nothing said of its type, as the address was before it had a name.
// A file names an object one way or the other, never both: two
// declarations of one symbol are two objects to GCC.
namespace raw {
extern unsigned char rdata_0089290C[] __asm__("rdata_0089290C");
extern unsigned char rdata_008B25C4[] __asm__("rdata_008B25C4");
extern unsigned char rdata_008C9C44[] __asm__("rdata_008C9C44");
extern unsigned char rdata_008C9F4C[] __asm__("rdata_008C9F4C");
}  // namespace raw

// The original's address of each label: the label is the address.
namespace at {
inline constexpr unsigned rdata_0089290C = 0x0089290Cu;
inline constexpr unsigned rdata_008B25C4 = 0x008B25C4u;
inline constexpr unsigned rdata_008C9C44 = 0x008C9C44u;
inline constexpr unsigned rdata_008C9F4C = 0x008C9F4Cu;
}  // namespace at


// Original 0x008DED18: ListIncsize_682140 unwind entry and FuncInfo (+8).
struct __attribute__((packed)) Rdata_008DED18 {
    int32_t next_state;
    NfsCodePtr action;
    uint32_t magic;
    int32_t max_state;
    NfsPtr unwind_map;
    uint32_t try_block_count;
    NfsPtr try_block_map;
    uint32_t ip_map_count;
    NfsPtr ip_map;
};
static_assert(sizeof(Rdata_008DED18) == 36);
static_assert(offsetof(Rdata_008DED18, magic) == 8);
static_assert(offsetof(Rdata_008DED18, unwind_map) == 16);
extern NFS_COPY_READONLY Rdata_008DED18 NFS_COPY_NAME(rdata_008DED18);

}  // namespace nfs::copy
