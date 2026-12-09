#pragma once

#include <cstddef>

namespace nfs::race {

// The class whose vtable is at 0x008A36E0.
// It is written at +0 by 0x005D89F0 (at 0x005D89F0), 0x005D8C70 (at 0x005D8C78), 0x005D92E0 (at 0x005D92E5).
// Offsets are from the bodies at 0x005D92E0, 0x005D89F0, 0x005D8C70;
// the size is not known.
struct Class_008A36E0 {
    unsigned field_0;
};

static_assert(offsetof(Class_008A36E0, field_0) == 0x0);

}  // namespace nfs::race
