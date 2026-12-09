// The objects of the copy of the original's data owned by `array`, by
// name: one `extern` declaration per label, of the type its definition has
// in bss.cpp, rdata.cpp, in `nfs::copy`. Code names an object
// here instead of its address in the original: `::nfs::copy::data_008EB1A8`
// for the whole object read with its own type, `NFS_AT(data_008EB290, 0x14)`
// for its address plus an offset (core/original.h). The definitions include
// this header, so a declaration that drifts from its definition does not
// compile. Written by scratchpad/item3/gen_copy.py.
#pragma once

#include "core/original_data/location.h"
#include "core/original_data/copy.h"

namespace nfs::copy {

extern uint32_t bss_0092C680 __asm__("bss_0092C680");
struct __attribute__((packed)) Bss_00911314 {
    NfsPtr field_00;
    NfsPtr field_04;
    uint32_t unk_08;
    uint32_t field_0C;
    uint8_t unk_10[8];
};
struct __attribute__((packed)) Bss_00913ED0 {
    NfsPtr field_00;
    NfsPtr field_04;
    uint32_t unk_08;
    uint32_t field_0C;
    uint8_t unk_10[80];
};
struct __attribute__((packed)) Bss_0092C68C {
    uint32_t unk_00;
    uint8_t unk_04[12];
};
struct __attribute__((packed)) Bss_0092D368 {
    NfsPtr field_00;
    NfsPtr field_04;
    uint32_t unk_08;
    uint32_t field_0C;
    uint8_t unk_10[640];
};
struct __attribute__((packed)) Bss_0092D5F8 {
    NfsPtr field_00;
    NfsPtr field_04;
    uint32_t unk_08;
    uint32_t field_0C;
    uint8_t unk_10[384];
};
struct __attribute__((packed)) Bss_0092FE50 {
    NfsPtr field_00;
    NfsPtr field_04;
    uint32_t unk_08;
    uint32_t field_0C;
    uint8_t unk_10[80];
};
using Rdata_008A7E80 = NfsCodePtr[12];
using Rdata_008AA2D4 = NfsCodePtr[126];
extern NFS_COPY_READONLY Rdata_008A7E80 rdata_008A7E80 __asm__("rdata_008A7E80");
extern NFS_COPY_READONLY Rdata_008AA2D4 rdata_008AA2D4 __asm__("rdata_008AA2D4");
extern Bss_00911314 bss_00911314 __asm__("bss_00911314");
extern Bss_00913ED0 bss_00913ED0 __asm__("bss_00913ED0");
extern uint32_t bss_00920468 __asm__("bss_00920468");
extern uint32_t bss_0092C684 __asm__("bss_0092C684");
extern uint32_t bss_0092C688 __asm__("bss_0092C688");
extern Bss_0092C68C bss_0092C68C __asm__("bss_0092C68C");
extern Bss_0092D368 bss_0092D368 __asm__("bss_0092D368");
extern Bss_0092D5F8 bss_0092D5F8 __asm__("bss_0092D5F8");
extern Bss_0092FE50 bss_0092FE50 __asm__("bss_0092FE50");

// The same objects as bytes, for NFS_AT: an address of the object and
// nothing said of its type, as the address was before it had a name.
// A file names an object one way or the other, never both: two
// declarations of one symbol are two objects to GCC.
namespace raw {
extern unsigned char bss_0092C680[] __asm__("bss_0092C680");
extern unsigned char rdata_008A7E80[] __asm__("rdata_008A7E80");
extern unsigned char rdata_008AA2D4[] __asm__("rdata_008AA2D4");
extern unsigned char bss_00911314[] __asm__("bss_00911314");
extern unsigned char bss_00913ED0[] __asm__("bss_00913ED0");
extern unsigned char bss_00920468[] __asm__("bss_00920468");
extern unsigned char bss_0092C684[] __asm__("bss_0092C684");
extern unsigned char bss_0092C688[] __asm__("bss_0092C688");
extern unsigned char bss_0092C68C[] __asm__("bss_0092C68C");
extern unsigned char bss_0092D368[] __asm__("bss_0092D368");
extern unsigned char bss_0092D5F8[] __asm__("bss_0092D5F8");
extern unsigned char bss_0092FE50[] __asm__("bss_0092FE50");
}  // namespace raw

// The original's address of each label: the label is the address.
namespace at {
inline constexpr unsigned bss_0092C680 = 0x0092C680u;
inline constexpr unsigned rdata_008A7E80 = 0x008A7E80u;
inline constexpr unsigned rdata_008AA2D4 = 0x008AA2D4u;
inline constexpr unsigned bss_00911314 = 0x00911314u;
inline constexpr unsigned bss_00913ED0 = 0x00913ED0u;
inline constexpr unsigned bss_00920468 = 0x00920468u;
inline constexpr unsigned bss_0092C684 = 0x0092C684u;
inline constexpr unsigned bss_0092C688 = 0x0092C688u;
inline constexpr unsigned bss_0092C68C = 0x0092C68Cu;
inline constexpr unsigned bss_0092D368 = 0x0092D368u;
inline constexpr unsigned bss_0092D5F8 = 0x0092D5F8u;
inline constexpr unsigned bss_0092FE50 = 0x0092FE50u;
}  // namespace at

}  // namespace nfs::copy

namespace nfs::array {

inline constexpr auto kPursuitCauseIdCounter = NFS_COPY_LOCATION(bss_0092C680);

}  // namespace nfs::array
