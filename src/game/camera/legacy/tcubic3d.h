#pragma once

#include <cstddef>

namespace nfs::camera {

// tCubic3D, as its methods read it. Offsets are from the bodies at
// 0x006517F0; `this` is the object itself in each. The size is not known.
struct tCubic3D {
    unsigned field_0;
    unsigned char pad_4[0x28];
    unsigned field_2c;
    unsigned char pad_30[0x28];
    unsigned field_58;
};
static_assert(offsetof(tCubic3D, field_0) == 0x0);
static_assert(offsetof(tCubic3D, field_2c) == 0x2c);
static_assert(offsetof(tCubic3D, field_58) == 0x58);

}  // namespace nfs::camera
