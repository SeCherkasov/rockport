#pragma once

#include <cstddef>

namespace nfs::init {

// The class whose vtable is at 0x008A76D0.
// It is written at +0 by 0x0063BFA0 (at 0x0063BFC1).
// Offsets are from the body at 0x0063BFA0;
// the size is not known.
struct Class_008A76D0 {
    unsigned field_0;
    unsigned char pad_4[0x4];
    unsigned field_8;
};

static_assert(offsetof(Class_008A76D0, field_0) == 0x0);
static_assert(offsetof(Class_008A76D0, field_8) == 0x8);

}  // namespace nfs::init
