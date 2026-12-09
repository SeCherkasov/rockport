#pragma once

#include <cstddef>

namespace nfs::audio {

// EAXDispatch, as its methods read it. Offsets are from the bodies at
// 0x007179B0, 0x00717A10; the size is not known (no constructor read).
struct EAXDispatch {
    unsigned char pad_0[0xc];
    unsigned field_c;
};
static_assert(offsetof(EAXDispatch, field_c) == 0xc);

}  // namespace nfs::audio
