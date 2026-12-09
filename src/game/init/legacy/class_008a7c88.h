#pragma once

#include <cstddef>

namespace nfs::init {

// The class whose vtable is at 0x008A7C88, as its methods read it. Read from
// the original: 0x0063AD30 stores it at +0x00 (0x0063AD58). Offsets are from
// the bodies at 0x0063AD30; the size is not known.
struct Class_008A7C88 {
    unsigned field_0;
    unsigned field_4;
    unsigned field_8;
};
static_assert(offsetof(Class_008A7C88, field_0) == 0x0);
static_assert(offsetof(Class_008A7C88, field_4) == 0x4);
static_assert(offsetof(Class_008A7C88, field_8) == 0x8);

}  // namespace nfs::init
