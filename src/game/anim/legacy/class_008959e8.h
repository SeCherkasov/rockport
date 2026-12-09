#pragma once

#include <cstddef>

namespace nfs::anim {

// The class whose vtable is at 0x008959E8 (stored at +0x0 by 0x00499850, 0x004A9D10), as
// its methods read it. Offsets are from the bodies at 0x004A9940, 0x004A9960; the size is not known
// (no allocation site read).
struct Class_008959E8 {
    unsigned char pad_0[0xc];
    void* field_c;
    unsigned char field_10;
};

static_assert(offsetof(Class_008959E8, field_c) == 0xc);
static_assert(offsetof(Class_008959E8, field_10) == 0x10);

}  // namespace nfs::anim
