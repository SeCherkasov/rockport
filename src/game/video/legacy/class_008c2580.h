#pragma once

#include <cstddef>

namespace nfs::video {

// The class whose vtable is at 0x008C2580 (0x007F71D0, 0x007F7232 store it
// at +0x0; 0x007F7208 is a slot of it). Offsets are from the bodies at
// 0x007F71D0 and 0x007F7232; the size is not known (no allocation site
// read).
struct Class_008C2580 {
    unsigned char pad_0[0x4];
    void* field_4;
    void* field_8;
    void* field_c;
    unsigned field_10;
};

static_assert(offsetof(Class_008C2580, field_4) == 0x4);
static_assert(offsetof(Class_008C2580, field_8) == 0x8);
static_assert(offsetof(Class_008C2580, field_c) == 0xc);
static_assert(offsetof(Class_008C2580, field_10) == 0x10);

}  // namespace nfs::video
