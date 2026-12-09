#pragma once

#include <cstddef>

namespace nfs::attrib {

// The class whose vtable is at 0x008B50D8, as its methods read it. Offsets are
// from the bodies at 0x0075EDE0 (called with the same this from 0x0075F010);
// the size is not known (no allocation site read).
struct Class_008B50D8 {
    unsigned char pad_0[0x1c];
    unsigned char field_1c;
};

static_assert(offsetof(Class_008B50D8, field_1c) == 0x1c);

}  // namespace nfs::attrib
