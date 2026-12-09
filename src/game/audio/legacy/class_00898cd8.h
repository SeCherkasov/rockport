#pragma once

#include <cstddef>

namespace nfs::audio {

// The class whose vtable is at 0x00898CD8, as its methods read it. Offsets
// are from the bodies at 0x004D9450; the size is not known (no constructor
// read).
struct Class_00898CD8 {
    unsigned char pad_0[0x38];
    unsigned char field_38;
};
static_assert(offsetof(Class_00898CD8, field_38) == 0x38);

}  // namespace nfs::audio
