#pragma once

#include <cstddef>

namespace nfs::world {

// Class_008B05AC: the object whose table at +0 is 0x008B05AC; 0x006EF2C0
// stores it at +0 (0x006EF2D6). Offsets are from the bodies at 0x006EF2C0.
// The full allocation size is not known. The two matrices are initialized
// by the constructor and borrowed by the base table.
struct Class_008B05AC {
    unsigned field_0;
    unsigned field_4;
    unsigned field_8;
    unsigned field_c;
    unsigned field_10;
    unsigned char unknown_14[0xc];
    unsigned firstTransform[16];
    unsigned secondTransform[16];
};
static_assert(offsetof(Class_008B05AC, field_0) == 0x0);
static_assert(offsetof(Class_008B05AC, field_4) == 0x4);
static_assert(offsetof(Class_008B05AC, field_8) == 0x8);
static_assert(offsetof(Class_008B05AC, field_c) == 0xc);
static_assert(offsetof(Class_008B05AC, field_10) == 0x10);
static_assert(offsetof(Class_008B05AC, firstTransform) == 0x20);
static_assert(offsetof(Class_008B05AC, secondTransform) == 0x60);

}  // namespace nfs::world
