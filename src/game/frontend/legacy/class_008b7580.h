#pragma once

#include <cstddef>

namespace nfs::frontend {

// The class whose vtable is at 0x008B7580.
// It is written at +0 by 0x007AA400 (at 0x007AA41A).
// Offsets are from the body at 0x007AA400;
// the size is not known.
struct Class_008B7580 {
    unsigned field_0;
    unsigned char pad_4[0x14];
    void* field_18;
    unsigned field_1c;
};

static_assert(offsetof(Class_008B7580, field_0) == 0x0);
static_assert(offsetof(Class_008B7580, field_18) == 0x18);
static_assert(offsetof(Class_008B7580, field_1c) == 0x1c);

}  // namespace nfs::frontend
