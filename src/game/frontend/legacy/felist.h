#pragma once

#include <cstddef>

namespace nfs::frontend {

// FEList, as its methods read it. Offsets are from the bodies at 0x005B5B70;
// the size is not known (no constructor read).
struct FEList {
    unsigned char pad_0[0x8];
    void* field_8;
};

static_assert(offsetof(FEList, field_8) == 0x8);

}  // namespace nfs::frontend
