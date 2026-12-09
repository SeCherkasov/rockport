#pragma once

#include <cstddef>

#include "core/original.h"

namespace nfs::sim {

// The class whose vtable is at 0x008B08AC, as its methods read it. Offsets
// are from the bodies at 0x006EEB70; the size is not known (no allocation
// read).
struct Class_008B08AC {
    static bool NFS_THISCALL FillRecord(void* storage, unsigned unused, void* out);

    unsigned char pad_0[0x1c];
    void* field_1c;
};
static_assert(offsetof(Class_008B08AC, field_1c) == 0x1c);

}  // namespace nfs::sim
