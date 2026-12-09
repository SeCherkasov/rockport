// The objects of the copy of the original's data owned by `egami`, by
// name: one `extern` declaration per label, of the type its definition has
// in rdata.cpp, in `nfs::copy`. Code names an object
// here instead of its address in the original: `::nfs::copy::data_008EB1A8`
// for the whole object read with its own type, `NFS_AT(data_008EB290, 0x14)`
// for its address plus an offset (core/original.h). The definitions include
// this header, so a declaration that drifts from its definition does not
// compile. Written by scratchpad/item3/gen_copy.py.
#pragma once

#include "core/original_data/copy.h"

namespace nfs::copy {
struct __attribute__((packed)) Rdata_008C1548 {
    uint32_t unk_00[17];
    uint8_t unk_44[20];
    uint32_t unk_58[6];
    uint8_t unk_70[8];
    uint32_t unk_78[5];
    uint8_t unk_8C[116];
};
struct __attribute__((packed)) Rdata_008C1898 {
    char field_00[21];
    uint8_t unk_15[3];
};
using Rdata_008C18E8 = char[20];
struct __attribute__((packed)) Rdata_008C18FC {
    char field_00[25];
    uint8_t unk_19[3];
};
struct __attribute__((packed)) Rdata_008C1918 {
    char field_00[7];
    uint8_t unk_07[1];
};
using Rdata_008C1920 = char[24];
struct __attribute__((packed)) Rdata_008C1A60 {
    char field_00[93];
    uint8_t unk_5D[3];
};
struct __attribute__((packed)) Rdata_008C1AC0 {
    char field_00[87];
    uint8_t unk_57[1];
    uint32_t unk_58[17];
    uint8_t unk_9C[20];
    uint32_t unk_B0[6];
    uint8_t unk_C8[8];
    uint32_t unk_D0[5];
    uint8_t unk_E4[116];
};
struct __attribute__((packed)) Rdata_008C1C18 {
    char field_00[23];
    uint8_t unk_17[1];
};
using Rdata_008C1C68 = char[20];
using Rdata_008C1C7C = char[20];
struct __attribute__((packed)) Rdata_008C1C90 {
    char field_00[25];
    uint8_t unk_19[3];
};
using Rdata_008C1CAC = char[20];
struct __attribute__((packed)) Rdata_008C1CC0 {
    char field_00[23];
    uint8_t unk_17[1];
};
extern NFS_COPY_READONLY Rdata_008C1548 rdata_008C1548 __asm__("rdata_008C1548");
extern NFS_COPY_READONLY Rdata_008C1898 rdata_008C1898 __asm__("rdata_008C1898");
extern NFS_COPY_READONLY Rdata_008C18E8 rdata_008C18E8 __asm__("rdata_008C18E8");
extern NFS_COPY_READONLY Rdata_008C18FC rdata_008C18FC __asm__("rdata_008C18FC");
extern NFS_COPY_READONLY Rdata_008C1918 rdata_008C1918 __asm__("rdata_008C1918");
extern NFS_COPY_READONLY Rdata_008C1920 rdata_008C1920 __asm__("rdata_008C1920");
extern NFS_COPY_READONLY Rdata_008C1A60 rdata_008C1A60 __asm__("rdata_008C1A60");
extern NFS_COPY_READONLY Rdata_008C1AC0 rdata_008C1AC0 __asm__("rdata_008C1AC0");
extern NFS_COPY_READONLY Rdata_008C1C18 rdata_008C1C18 __asm__("rdata_008C1C18");
extern NFS_COPY_READONLY Rdata_008C1C68 rdata_008C1C68 __asm__("rdata_008C1C68");
extern NFS_COPY_READONLY Rdata_008C1C7C rdata_008C1C7C __asm__("rdata_008C1C7C");
extern NFS_COPY_READONLY Rdata_008C1C90 rdata_008C1C90 __asm__("rdata_008C1C90");
extern NFS_COPY_READONLY Rdata_008C1CAC rdata_008C1CAC __asm__("rdata_008C1CAC");
extern NFS_COPY_READONLY Rdata_008C1CC0 rdata_008C1CC0 __asm__("rdata_008C1CC0");

// The same objects as bytes, for NFS_AT: an address of the object and
// nothing said of its type, as the address was before it had a name.
// A file names an object one way or the other, never both: two
// declarations of one symbol are two objects to GCC.
namespace raw {
extern unsigned char rdata_008C1548[] __asm__("rdata_008C1548");
extern unsigned char rdata_008C1898[] __asm__("rdata_008C1898");
extern unsigned char rdata_008C18E8[] __asm__("rdata_008C18E8");
extern unsigned char rdata_008C18FC[] __asm__("rdata_008C18FC");
extern unsigned char rdata_008C1918[] __asm__("rdata_008C1918");
extern unsigned char rdata_008C1920[] __asm__("rdata_008C1920");
extern unsigned char rdata_008C1A60[] __asm__("rdata_008C1A60");
extern unsigned char rdata_008C1AC0[] __asm__("rdata_008C1AC0");
extern unsigned char rdata_008C1C18[] __asm__("rdata_008C1C18");
extern unsigned char rdata_008C1C68[] __asm__("rdata_008C1C68");
extern unsigned char rdata_008C1C7C[] __asm__("rdata_008C1C7C");
extern unsigned char rdata_008C1C90[] __asm__("rdata_008C1C90");
extern unsigned char rdata_008C1CAC[] __asm__("rdata_008C1CAC");
extern unsigned char rdata_008C1CC0[] __asm__("rdata_008C1CC0");
}  // namespace raw

// The original's address of each label: the label is the address.
namespace at {
inline constexpr unsigned rdata_008C1548 = 0x008C1548u;
inline constexpr unsigned rdata_008C1898 = 0x008C1898u;
inline constexpr unsigned rdata_008C18E8 = 0x008C18E8u;
inline constexpr unsigned rdata_008C18FC = 0x008C18FCu;
inline constexpr unsigned rdata_008C1918 = 0x008C1918u;
inline constexpr unsigned rdata_008C1920 = 0x008C1920u;
inline constexpr unsigned rdata_008C1A60 = 0x008C1A60u;
inline constexpr unsigned rdata_008C1AC0 = 0x008C1AC0u;
inline constexpr unsigned rdata_008C1C18 = 0x008C1C18u;
inline constexpr unsigned rdata_008C1C68 = 0x008C1C68u;
inline constexpr unsigned rdata_008C1C7C = 0x008C1C7Cu;
inline constexpr unsigned rdata_008C1C90 = 0x008C1C90u;
inline constexpr unsigned rdata_008C1CAC = 0x008C1CACu;
inline constexpr unsigned rdata_008C1CC0 = 0x008C1CC0u;
}  // namespace at

}  // namespace nfs::copy
