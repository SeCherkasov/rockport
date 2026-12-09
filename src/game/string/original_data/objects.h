// The objects of the copy of the original's data owned by `string`, by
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
using Rdata_008B74D4 = char[8];
using Rdata_008B74DC = char[8];
extern NFS_COPY_READONLY Rdata_008B74D4 rdata_008B74D4 __asm__("rdata_008B74D4");
extern NFS_COPY_READONLY Rdata_008B74DC rdata_008B74DC __asm__("rdata_008B74DC");

// The same objects as bytes, for NFS_AT: an address of the object and
// nothing said of its type, as the address was before it had a name.
// A file names an object one way or the other, never both: two
// declarations of one symbol are two objects to GCC.
namespace raw {
extern unsigned char rdata_008B74D4[] __asm__("rdata_008B74D4");
extern unsigned char rdata_008B74DC[] __asm__("rdata_008B74DC");
}  // namespace raw

// The original's address of each label: the label is the address.
namespace at {
inline constexpr unsigned rdata_008B74D4 = 0x008B74D4u;
inline constexpr unsigned rdata_008B74DC = 0x008B74DCu;
}  // namespace at

}  // namespace nfs::copy
