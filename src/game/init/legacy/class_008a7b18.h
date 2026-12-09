#pragma once

#include <cstddef>

namespace nfs::init {

// Class_008A7B18: the object whose table at +0 is 0x008A7B18; 0x0062EF00
// stores it at +0 (0x0062EF32). Offsets are from the bodies at 0x0062EF00.
// The size is not known (no allocation read). A field is declared only where
// every body reads it as one type; the rest stay At<>.
struct Class_008A7B18 {
    unsigned field_0;
    unsigned field_4;
    unsigned char pad_8[0x4];
    int field_c;
};
static_assert(offsetof(Class_008A7B18, field_0) == 0x0);
static_assert(offsetof(Class_008A7B18, field_4) == 0x4);
static_assert(offsetof(Class_008A7B18, field_c) == 0xc);

}  // namespace nfs::init
