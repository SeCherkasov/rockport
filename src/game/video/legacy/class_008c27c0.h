#pragma once

#include <cstddef>

namespace nfs::video {

// The class whose vtable is at 0x008C27C0 (0x007FA2B8, 0x007FA2F6,
// 0x007FA310, 0x007FA317 are slots of it). Offsets are from the bodies at
// 0x007FA2B8, 0x007FA310 and 0x007FA317; the size is not known (no
// allocation site read).
struct Class_008C27C0 {
    unsigned char pad_0[0x4];
    unsigned field_4;
    int field_8;
    unsigned char pad_c[0x4];
    int field_10;
};

static_assert(offsetof(Class_008C27C0, field_4) == 0x4);
static_assert(offsetof(Class_008C27C0, field_8) == 0x8);
static_assert(offsetof(Class_008C27C0, field_10) == 0x10);

}  // namespace nfs::video
