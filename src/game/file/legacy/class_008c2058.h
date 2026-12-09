#pragma once

#include <cstddef>

namespace nfs::file {

// The class whose vtable is at 0x008C2058.
// It is written at +0 by 0x007EE8AA (at 0x007EE8C3).
// Offsets are from the body at 0x007EE8AA;
// the size is not known.
struct Class_008C2058 {
    unsigned field_0;
    unsigned char pad_4[0x10];
    unsigned field_14;
};

static_assert(offsetof(Class_008C2058, field_0) == 0x0);
static_assert(offsetof(Class_008C2058, field_14) == 0x14);

}  // namespace nfs::file
