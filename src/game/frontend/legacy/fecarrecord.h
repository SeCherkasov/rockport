#pragma once

#include <cstddef>

namespace nfs::frontend {

// FECarRecord, as its methods read it. Offsets are from the bodies at
// 0x00591160; the size is not known (no constructor read).
struct FECarRecord {
    unsigned char pad_0[0x4];
    unsigned field_4;
};

static_assert(offsetof(FECarRecord, field_4) == 0x4);

}  // namespace nfs::frontend
