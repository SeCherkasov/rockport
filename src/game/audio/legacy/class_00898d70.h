#pragma once

#include <cstddef>

namespace nfs::audio {

// The class whose vtable is at 0x00898D70, as its methods read it. Offsets
// are from the bodies at 0x004E62D0; the size is not known (no constructor
// read).
struct Class_00898D70 {
    unsigned char pad_0[0x18];
    unsigned char field_18;
};
static_assert(offsetof(Class_00898D70, field_18) == 0x18);

}  // namespace nfs::audio
