#pragma once

#include <cstddef>

namespace nfs::dead {

// The class whose vtable is at 0x008B2224, as its methods read it. The
// table is stored at +0x0 by 0x0070C440. Offsets are from the bodies at
// 0x0070C440; the size is not known (no allocation read).
struct Class_008B2224 {
    unsigned field_0;
};
static_assert(offsetof(Class_008B2224, field_0) == 0x0);

}  // namespace nfs::dead
