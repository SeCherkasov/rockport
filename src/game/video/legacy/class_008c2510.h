#pragma once

#include <cstddef>

namespace nfs::video {

// The class whose vtable is at 0x008C2510, as its methods read it. The
// table is stored at +0x0 by 0x007F7159, 0x007F7160, 0x007F728C. Offsets
// are from the bodies at 0x007F7159, 0x007F728C; the size is not known (no
// allocation read).
struct Class_008C2510 {
    unsigned field_0;
};
static_assert(offsetof(Class_008C2510, field_0) == 0x0);

}  // namespace nfs::video
