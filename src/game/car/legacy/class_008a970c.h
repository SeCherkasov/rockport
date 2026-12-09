#pragma once

#include <cstddef>

namespace nfs::car {

// The part that carries the table 0x008A970C. The constructors plant it at
// +0x08 of their object, next to 0x008A9714 at +0x00 (0x00670BEA,
// 0x00670C95); the offsets here are from that part. The body at 0x00685000
// stands in its slot 1 (the merged table 0x008A9504, slot 131). The size is
// not known.
struct Class_008A970C {
    unsigned char pad_0[0x40];
    unsigned field_40;
};
static_assert(offsetof(Class_008A970C, field_40) == 0x40);

}  // namespace nfs::car
