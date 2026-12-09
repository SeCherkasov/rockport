#pragma once

#include <cstddef>

namespace nfs::audio {

// The class whose vtable is at 0x00896A30, as its methods read it. Offsets
// are from the bodies at 0x004AFB20, 0x004AFB40; the size is not known (no
// constructor read).
struct Class_00896A30 {
    unsigned char pad_0[0x34];
    unsigned field_34;
    unsigned char pad_38[0xc];
    unsigned char field_44;
};
static_assert(offsetof(Class_00896A30, field_34) == 0x34);
static_assert(offsetof(Class_00896A30, field_44) == 0x44);

}  // namespace nfs::audio
