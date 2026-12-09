#pragma once

#include <cstddef>

namespace nfs::frontend {

// UIOnlineEAM_Options, as its methods read it. Offsets are from the bodies at
// 0x0053FCD0; the size is not known (no allocation site read).
struct UIOnlineEAM_Options {
    unsigned char pad_0[0x10];
    const char* field_10;
};

static_assert(offsetof(UIOnlineEAM_Options, field_10) == 0x10);

}  // namespace nfs::frontend
