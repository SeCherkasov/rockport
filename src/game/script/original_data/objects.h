// The objects of the copy of the original's data owned by `script`, by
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
struct __attribute__((packed)) Bss_00910F08 {
    char text[256];
};
struct __attribute__((packed)) Rdata_00894254 {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_008943E8 {
    char field_00[14];
    uint8_t unk_0E[2];
};
using Rdata_008943F8 = char[28];
struct __attribute__((packed)) Rdata_00894414 {
    char field_00[38];
    uint8_t unk_26[2];
};
using Rdata_0089443C = char[44];
struct __attribute__((packed)) Rdata_00894498 {
    char field_00[43];
    uint8_t unk_2B[5];
};
struct __attribute__((packed)) Rdata_00894528 {
    char field_00[46];
    uint8_t unk_2E[2];
};
extern NFS_COPY_READONLY Rdata_00894254 rdata_00894254 __asm__("rdata_00894254");
extern NFS_COPY_READONLY Rdata_008943E8 rdata_008943E8 __asm__("rdata_008943E8");
extern NFS_COPY_READONLY Rdata_008943F8 rdata_008943F8 __asm__("rdata_008943F8");
extern NFS_COPY_READONLY Rdata_00894414 rdata_00894414 __asm__("rdata_00894414");
extern NFS_COPY_READONLY Rdata_0089443C rdata_0089443C __asm__("rdata_0089443C");
extern NFS_COPY_READONLY Rdata_00894498 rdata_00894498 __asm__("rdata_00894498");
extern NFS_COPY_READONLY Rdata_00894528 rdata_00894528 __asm__("rdata_00894528");
extern Bss_00910F08 bss_00910F08 __asm__("bss_00910F08");

// The same objects as bytes, for NFS_AT: an address of the object and
// nothing said of its type, as the address was before it had a name.
// A file names an object one way or the other, never both: two
// declarations of one symbol are two objects to GCC.
namespace raw {
extern unsigned char rdata_00894254[] __asm__("rdata_00894254");
extern unsigned char rdata_008943E8[] __asm__("rdata_008943E8");
extern unsigned char rdata_008943F8[] __asm__("rdata_008943F8");
extern unsigned char rdata_00894414[] __asm__("rdata_00894414");
extern unsigned char rdata_0089443C[] __asm__("rdata_0089443C");
extern unsigned char rdata_00894498[] __asm__("rdata_00894498");
extern unsigned char rdata_00894528[] __asm__("rdata_00894528");
extern unsigned char bss_00910F08[] __asm__("bss_00910F08");
}  // namespace raw

// The original's address of each label: the label is the address.
namespace at {
inline constexpr unsigned rdata_00894254 = 0x00894254u;
inline constexpr unsigned rdata_008943E8 = 0x008943E8u;
inline constexpr unsigned rdata_008943F8 = 0x008943F8u;
inline constexpr unsigned rdata_00894414 = 0x00894414u;
inline constexpr unsigned rdata_0089443C = 0x0089443Cu;
inline constexpr unsigned rdata_00894498 = 0x00894498u;
inline constexpr unsigned rdata_00894528 = 0x00894528u;
inline constexpr unsigned bss_00910F08 = 0x00910F08u;
}  // namespace at

}  // namespace nfs::copy
