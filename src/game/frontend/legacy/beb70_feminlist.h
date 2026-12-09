#pragma once

#include <cstddef>

namespace nfs::frontend {

// BEB70::FEMinList, as its methods read it. Offsets are from the bodies at
// 0x005BEB70; the size is not known (no constructor read).
struct BEB70_FEMinList {
    unsigned field_0;
};
static_assert(offsetof(BEB70_FEMinList, field_0) == 0x0);

}  // namespace nfs::frontend
