#pragma once

#include <cstddef>

namespace nfs::ai {

// The class whose vtable is at 0x008918D8, as its methods read it. The
// table is tied to the class: the constructor 0x00430910 stores it (at
// 0x0043091D). The other bodies get `this` passed on from those; each link
// is checked against the original. Offsets are from the bodies at
// 0x00430910; the size is not known (no allocation read).
struct Class_008918D8 {
    unsigned field_0;
};
static_assert(offsetof(Class_008918D8, field_0) == 0x0);

}  // namespace nfs::ai
