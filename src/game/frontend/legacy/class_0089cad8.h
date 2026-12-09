#pragma once

#include <cstddef>

namespace nfs::frontend {

// The class whose vtable is at 0x0089CAD8, as its methods read it. The
// table is stored at +0x0 by 0x00523150, 0x00523190. Offsets are from the
// bodies at 0x00523190; the size is not known (no allocation read).
struct Class_0089CAD8 {
    unsigned field_0;
};
static_assert(offsetof(Class_0089CAD8, field_0) == 0x0);

}  // namespace nfs::frontend
