#pragma once

#include <cstddef>

namespace nfs::frontend {

// pm_SwitchToTuning, as its methods read it (vtable 0x0089C26C, constructor
// 0x0051D840). Offsets are from the body at 0x0052B340; the size is not known
// (no allocation site read).
struct pm_SwitchToTuning {
    unsigned char pad_0[0x22];
    char field_22;
};

static_assert(offsetof(pm_SwitchToTuning, field_22) == 0x22);

}  // namespace nfs::frontend
