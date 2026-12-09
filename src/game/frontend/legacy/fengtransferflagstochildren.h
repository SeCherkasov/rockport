#pragma once

#include <cstddef>

namespace nfs::frontend {

// FEngTransferFlagsToChildren, as its methods read it. Offsets are from the
// bodies at 0x00516270; the size is not known (no constructor read).
struct FEngTransferFlagsToChildren {
    unsigned char pad_0[0x4];
    unsigned field_4;
};

static_assert(offsetof(FEngTransferFlagsToChildren, field_4) == 0x4);

}  // namespace nfs::frontend
