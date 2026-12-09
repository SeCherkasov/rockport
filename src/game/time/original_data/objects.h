// The objects of the copy of the original's data owned by `time`, by
// name: one `extern` declaration per label, of the type its definition has
// in data.cpp, rdata.cpp, in `nfs::copy`. Code names an object
// here instead of its address in the original: `::nfs::copy::data_008EB1A8`
// for the whole object read with its own type, `NFS_AT(data_008EB290, 0x14)`
// for its address plus an offset (core/original.h). The definitions include
// this header, so a declaration that drifts from its definition does not
// compile. Written by scratchpad/item3/gen_copy.py.
#pragma once

#include "core/original_data/copy.h"

namespace nfs::copy {
extern NFS_COPY_READONLY float rdata_008941FC __asm__("rdata_008941FC");
extern int32_t realTimeTicks __asm__("realTimeTicks");
extern float data_008F8300 __asm__("data_008F8300");

// The same objects as bytes, for NFS_AT: an address of the object and
// nothing said of its type, as the address was before it had a name.
// A file names an object one way or the other, never both: two
// declarations of one symbol are two objects to GCC.
namespace raw {
extern unsigned char rdata_008941FC[] __asm__("rdata_008941FC");
extern unsigned char realTimeTicks[] __asm__("realTimeTicks");
extern unsigned char data_008F8300[] __asm__("data_008F8300");
}  // namespace raw

// The original's address of each label: the label is the address.
namespace at {
inline constexpr unsigned rdata_008941FC = 0x008941FCu;
inline constexpr unsigned realTimeTicks = 0x008F82F4u;
inline constexpr unsigned data_008F8300 = 0x008F8300u;
}  // namespace at

}  // namespace nfs::copy
