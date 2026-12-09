#pragma once

#include <cstddef>

namespace nfs::frontend {

// Class_0089C2D4: the object whose table at +0 is 0x0089C2D4; 0x0051E370
// stores it at +0 (0x0051E3A7). Offsets are from the bodies at 0x0051E370.
// The size is not known (no allocation read). A field is declared only where
// every body reads it as one type; the rest stay At<>.
struct Class_0089C2D4 {
    unsigned field_0;
    unsigned char pad_4[0x14];
    unsigned field_18;
    unsigned field_1c;
    unsigned field_20;
    unsigned field_24;
    unsigned field_28;
    unsigned field_2c;
    unsigned field_30;
};
static_assert(offsetof(Class_0089C2D4, field_0) == 0x0);
static_assert(offsetof(Class_0089C2D4, field_18) == 0x18);
static_assert(offsetof(Class_0089C2D4, field_1c) == 0x1c);
static_assert(offsetof(Class_0089C2D4, field_20) == 0x20);
static_assert(offsetof(Class_0089C2D4, field_24) == 0x24);
static_assert(offsetof(Class_0089C2D4, field_28) == 0x28);
static_assert(offsetof(Class_0089C2D4, field_2c) == 0x2c);
static_assert(offsetof(Class_0089C2D4, field_30) == 0x30);

}  // namespace nfs::frontend
