#pragma once

#include <cstddef>

namespace nfs::car {

// The class whose vtable is at 0x008AC9B0.
// The table holds 0x0068BFE0, 0x0068C010.
// Offsets are from the bodies at 0x0068BFE0, 0x0068C010;
// the size is not known.
struct Class_008AC9B0 {
    unsigned char pad_0[0x8];
    void* field_8;
};

static_assert(offsetof(Class_008AC9B0, field_8) == 0x8);

}  // namespace nfs::car
