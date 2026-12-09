#pragma once

#include <cstddef>

namespace nfs::init {

// The class whose vtable is at 0x008A69A4.
// It is written at +0 by 0x00621290 (at 0x006212AD).
// Offsets are from the body at 0x00621290;
// the size is not known.
struct Class_008A69A4 {
    unsigned field_0;
};

static_assert(offsetof(Class_008A69A4, field_0) == 0x0);

}  // namespace nfs::init
