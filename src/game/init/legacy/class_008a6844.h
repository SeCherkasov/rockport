#pragma once

#include <cstddef>

namespace nfs::init {

// The class whose vtable is at 0x008A6844, as its methods read it: the body
// at 0x006209E0 stores it at +0x00 (at 0x006209F1); the body at 0x0062AC30
// stores it at +0x00 (at 0x0062AC4D). Offsets are from the bodies at
// 0x006209E0, 0x0062AC30; the size is not known (no allocation site read).
struct Class_008A6844 {
    unsigned field_0;
    unsigned field_4;
};

static_assert(offsetof(Class_008A6844, field_0) == 0x0);
static_assert(offsetof(Class_008A6844, field_4) == 0x4);

}  // namespace nfs::init
