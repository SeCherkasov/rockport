#pragma once

#include <cstddef>

namespace nfs::frontend {

// The class whose vtable is at 0x008A2E04, as its methods read it. The
// table is stored at +0x0 by 0x005BC6C0, 0x005BC700. Offsets are from the
// bodies at 0x005BC700; the size is not known (no allocation read).
struct Class_008A2E04 {
    unsigned field_0;
};
static_assert(offsetof(Class_008A2E04, field_0) == 0x0);

}  // namespace nfs::frontend
