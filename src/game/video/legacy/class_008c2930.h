#pragma once

#include <cstddef>

namespace nfs::video {

// Class_008C2930: the object whose table at +0 is 0x008C2930; 0x007FA8F6 is
// one of its slots. Offsets are from the bodies at 0x007FA6D1, 0x007FA8F6.
// The size is not known (no allocation read). A field is declared only where
// every body reads it as one type; the rest stay At<>.
struct Class_008C2930 {
    unsigned char pad_0[0x4];
    float field_4;
    int field_8;
    int field_c;
    int field_10;
    int field_14;
};
static_assert(offsetof(Class_008C2930, field_4) == 0x4);
static_assert(offsetof(Class_008C2930, field_8) == 0x8);
static_assert(offsetof(Class_008C2930, field_c) == 0xc);
static_assert(offsetof(Class_008C2930, field_10) == 0x10);
static_assert(offsetof(Class_008C2930, field_14) == 0x14);

}  // namespace nfs::video
