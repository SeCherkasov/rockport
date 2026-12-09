#pragma once

#include "core/original.h"

#include <cstddef>

namespace nfs::frontend {

// The class whose vtable is at 0x008B68F0, as its methods read it. Read from
// the original: 0x007916D0 stores it at +0x00 (0x007916D8). Offsets are from
// the bodies at 0x007916D0; the size is not known.
struct Class_008B68F0 {
    unsigned field_0;
    void* field_4;

    static void NFS_THISCALL DestroyStorage(void* storage);
};
static_assert(offsetof(Class_008B68F0, field_0) == 0x0);
static_assert(offsetof(Class_008B68F0, field_4) == 0x4);

}  // namespace nfs::frontend
