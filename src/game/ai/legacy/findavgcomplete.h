#pragma once

#include <cstddef>

namespace nfs::ai {

// FindAvgComplete, as its methods read it. Offsets are from the bodies at
// 0x00408FA0; the size is not known (no constructor read).
struct FindAvgComplete {
    float field_0;
};

static_assert(offsetof(FindAvgComplete, field_0) == 0x0);

}  // namespace nfs::ai
