#pragma once

#include <cstddef>

namespace nfs::attrib {

// The class whose vtable is at 0x008A332C, as its methods read it: the body
// at 0x005C7590 stores it at +0x00 (at 0x005C7594). Offsets are from the
// bodies at 0x005C7590; the size is not known (no allocation site read).
struct Class_008A332C {
    unsigned field_0;
    unsigned char field_4;
    unsigned char field_5;
};

static_assert(offsetof(Class_008A332C, field_0) == 0x0);
static_assert(offsetof(Class_008A332C, field_4) == 0x4);
static_assert(offsetof(Class_008A332C, field_5) == 0x5);

}  // namespace nfs::attrib
