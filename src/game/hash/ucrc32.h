#pragma once

#include <cstddef>

namespace nfs::hash {

// UCrc32, as its methods read it. Offsets are from the bodies at 0x004023C0;
// `this` is the object itself in each. The size is not known.
struct UCrc32 {
    unsigned field_0;
};
static_assert(offsetof(UCrc32, field_0) == 0x0);

}  // namespace nfs::hash
