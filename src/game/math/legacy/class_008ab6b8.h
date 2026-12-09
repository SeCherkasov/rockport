#pragma once

#include <cstddef>

namespace nfs::math {

// Class_008AB6B8: the object whose table at +0 is 0x008AB6B8; 0x006A02F0 is
// one of its slots. Offsets are from the bodies at 0x006A02F0. The size is
// not known (no allocation read). A field is declared only where every body
// reads it as one type; the rest stay At<>.
struct Class_008AB6B8 {
    unsigned char pad_0[0x14];
    int field_14;
    unsigned char pad_18[0xc4];
    const void* field_dc;
    unsigned char pad_e0[0x40];
    float field_120;
};
static_assert(offsetof(Class_008AB6B8, field_14) == 0x14);
static_assert(offsetof(Class_008AB6B8, field_dc) == 0xdc);
static_assert(offsetof(Class_008AB6B8, field_120) == 0x120);

}  // namespace nfs::math
