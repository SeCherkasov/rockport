#pragma once

#include <cstddef>

namespace nfs::video {

// The class whose vtable is at 0x008C27A8, as its methods read it. Read from
// the original: 0x007F9CE8 stores it at +0x00 (0x007F9CF2). Offsets are from
// the bodies at 0x007F9CE8; the size is not known.
struct Class_008C27A8 {
    unsigned field_0;
};
static_assert(offsetof(Class_008C27A8, field_0) == 0x0);

}  // namespace nfs::video
