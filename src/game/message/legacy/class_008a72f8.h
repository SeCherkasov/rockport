#pragma once

#include <cstddef>

namespace nfs::message {

// The class whose vtable is at 0x008A72F8, as its methods read it. Read from
// the original: 0x00641A30 stores it at +0x00 (0x00641A53). Offsets are from
// the bodies at 0x00641A30; the size is not known.
struct Class_008A72F8 {
    unsigned field_0;
    unsigned char pad_4[0x4];
    unsigned field_8;
};
static_assert(offsetof(Class_008A72F8, field_0) == 0x0);
static_assert(offsetof(Class_008A72F8, field_8) == 0x8);

}  // namespace nfs::message
