#pragma once

#include <cstddef>

namespace nfs::video {

// The class whose vtable is at 0x008C27A0, as its methods read it. The
// constructor 0x007F9A44 stores the table at +0 (at 0x007F9A4E). Offsets are
// from the body at 0x007F9A44 (this-flow attribution); the size is not known
// (no allocation site read).
struct Class_008C27A0 {
    unsigned field_0;
};
static_assert(offsetof(Class_008C27A0, field_0) == 0x0);

}  // namespace nfs::video
