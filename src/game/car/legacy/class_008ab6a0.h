#pragma once

#include <cstddef>

namespace nfs::car {

// The class whose vtable is at 0x008AB6A0, as its methods read it. The
// table: the instructions at 0x006A01E3, 0x006B3912 carry it as an
// immediate; its slot 5 is 0x00691AA0. Offsets are from the body at
// 0x00691AA0; the size is not known.
struct Class_008AB6A0 {
    unsigned char pad_0[0x130];
    unsigned field_130;
};
static_assert(offsetof(Class_008AB6A0, field_130) == 0x130);

}  // namespace nfs::car
