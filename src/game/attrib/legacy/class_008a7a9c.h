#pragma once

#include <cstddef>

namespace nfs::attrib {

// The class whose vtable is at 0x008A7A9C, as its methods read it. Offsets are
// from the bodies at 0x0062AA90 (stores the table at +0x00); the size is not
// known (no allocation site read).
struct Class_008A7A9C {
    unsigned field_0;
    unsigned field_4;
    unsigned field_8;
};

static_assert(offsetof(Class_008A7A9C, field_0) == 0x0);
static_assert(offsetof(Class_008A7A9C, field_4) == 0x4);
static_assert(offsetof(Class_008A7A9C, field_8) == 0x8);

}  // namespace nfs::attrib
