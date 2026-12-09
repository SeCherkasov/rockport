#pragma once

#include <cstddef>

namespace nfs::sim {

// The class whose vtable is at 0x008B0994, as its methods read it. Read from
// the original: 0x006F5140 is slot 1 of the table. Offsets are from the bodies
// at 0x006F5140; the size is not known.
struct Class_008B0994 {
    unsigned char pad_0[0x38];
    int field_38;
};
static_assert(offsetof(Class_008B0994, field_38) == 0x38);

}  // namespace nfs::sim
