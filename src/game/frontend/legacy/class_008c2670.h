#pragma once

#include <cstddef>

namespace nfs::frontend {

// The class whose vtable is at 0x008C2670, as its methods read it. Offsets are
// from the bodies at 0x007F7605 (a slot of the table); the size is not known
// (no allocation site read).
struct Class_008C2670 {
    unsigned char pad_0[0x14];
    void* field_14;
};

static_assert(offsetof(Class_008C2670, field_14) == 0x14);

}  // namespace nfs::frontend
