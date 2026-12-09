#pragma once

#include "core/original.h"

#include <cstddef>

namespace nfs::frontend {

// StatsPanel, as its methods read it. Offsets are from the bodies at
// 0x0057D570; `this` is the object itself in each. The size is not known.
struct StatsPanel {
    unsigned dispatchTable;
    void* field_4;
    unsigned char pad_8[0x8];
    char* field_10;
    char* field_14;

    void Destroy();
    static void NFS_THISCALL DestroyElement(void* storage);
    static StatsPanel* NFS_THISCALL DeleteStorage(StatsPanel* self, unsigned flags);
};
static_assert(offsetof(StatsPanel, field_4) == 0x4);
static_assert(offsetof(StatsPanel, field_10) == 0x10);
static_assert(offsetof(StatsPanel, field_14) == 0x14);

}  // namespace nfs::frontend
