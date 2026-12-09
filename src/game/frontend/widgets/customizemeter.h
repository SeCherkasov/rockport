#pragma once

#include <cstddef>

namespace nfs::frontend {

// CustomizeMeter, as its methods read it. Offsets are from the bodies at
// 0x007A5C10; the size is not known (no constructor read).
struct CustomizeMeter {
    unsigned char pad_0[0x4c];
    void* field_4c;
};

static_assert(offsetof(CustomizeMeter, field_4c) == 0x4c);

}  // namespace nfs::frontend
