// The objects of the copy of the original's data owned by `text`, by
// name: one `extern` declaration per label, of the type its definition has
// in bss.cpp, in `nfs::copy`. Code names an object
// here instead of its address in the original: `::nfs::copy::data_008EB1A8`
// for the whole object read with its own type, `NFS_AT(data_008EB290, 0x14)`
// for its address plus an offset (core/original.h). The definitions include
// this header, so a declaration that drifts from its definition does not
// compile. Written by scratchpad/item3/gen_copy.py.
#pragma once

#include "core/original_data/copy.h"

namespace nfs::copy {
extern uint32_t lineEditorCapacity __asm__("bss_00982C28");
extern uint32_t lineEditorActiveWord __asm__("bss_00982C24");
extern uint32_t lineEditorCaret __asm__("bss_00982C20");
extern uint32_t lineEditorLength __asm__("bss_00982C1C");
struct __attribute__((packed)) Group_00982C2C {
    uint8_t bss_00982C2C;
    uint8_t bss_00982C2D;
    uint8_t bss_00982C2E;
    uint8_t bss_00982C2F;
};
extern NfsPtr bss_00982C18 __asm__("bss_00982C18");
extern uint8_t bss_00982C2C __asm__("bss_00982C2C");
extern uint8_t bss_00982C2D __asm__("bss_00982C2D");
extern uint8_t bss_00982C2E __asm__("bss_00982C2E");
extern uint8_t bss_00982C2F __asm__("bss_00982C2F");

// The same objects as bytes, for NFS_AT: an address of the object and
// nothing said of its type, as the address was before it had a name.
// A file names an object one way or the other, never both: two
// declarations of one symbol are two objects to GCC.
namespace raw {
extern unsigned char lineEditorCapacity[] __asm__("bss_00982C28");
extern unsigned char lineEditorActiveWord[] __asm__("bss_00982C24");
extern unsigned char lineEditorCaret[] __asm__("bss_00982C20");
extern unsigned char lineEditorLength[] __asm__("bss_00982C1C");
extern unsigned char bss_00982C18[] __asm__("bss_00982C18");
extern unsigned char bss_00982C2C[] __asm__("bss_00982C2C");
extern unsigned char bss_00982C2D[] __asm__("bss_00982C2D");
extern unsigned char bss_00982C2E[] __asm__("bss_00982C2E");
extern unsigned char bss_00982C2F[] __asm__("bss_00982C2F");
}  // namespace raw

// The original's address of each label: the label is the address.
namespace at {
inline constexpr unsigned lineEditorCapacity = 0x00982C28u;
inline constexpr unsigned lineEditorActiveWord = 0x00982C24u;
inline constexpr unsigned lineEditorCaret = 0x00982C20u;
inline constexpr unsigned lineEditorLength = 0x00982C1Cu;
inline constexpr unsigned bss_00982C18 = 0x00982C18u;
inline constexpr unsigned bss_00982C2C = 0x00982C2Cu;
inline constexpr unsigned bss_00982C2D = 0x00982C2Du;
inline constexpr unsigned bss_00982C2E = 0x00982C2Eu;
inline constexpr unsigned bss_00982C2F = 0x00982C2Fu;
}  // namespace at

}  // namespace nfs::copy
