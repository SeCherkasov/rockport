#pragma once

#include <cstddef>

namespace nfs::ai {

// The class whose vtable is at 0x008911FC, as its methods read it. The
// table is tied to the class: it holds 0x0042FBB0 in its slots. The other
// bodies get `this` passed on from those; each link is checked against the
// original. Offsets are from the bodies at 0x007781E0; the size is not
// known (no allocation read).
struct Class_008911FC {
    unsigned char pad_0[0xc0];
    unsigned char field_c0;
    unsigned char pad_c1[0x3d];
    unsigned short field_fe;
};
static_assert(offsetof(Class_008911FC, field_c0) == 0xc0);
static_assert(offsetof(Class_008911FC, field_fe) == 0xfe);

}  // namespace nfs::ai
