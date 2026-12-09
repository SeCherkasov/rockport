#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::world { struct WRoadNav; }

namespace nfs::ai {

// path_spot, as its methods read it. Offsets are from the bodies at
// 0x00408B00, 0x00408BC0; the size is not known (no allocation site read).
struct path_spot {
    // Apply this path record to the explicitly supplied navigation probe.
    static void NFS_THISCALL InitializeNavigator(const path_spot* self,
        world::WRoadNav* target, const float* extra);

    short field_0;
    unsigned char pad_2[0x2];
    int field_4;
    float field_8;
    unsigned field_c;
};

static_assert(offsetof(path_spot, field_0) == 0x0);
static_assert(offsetof(path_spot, field_4) == 0x4);
static_assert(offsetof(path_spot, field_8) == 0x8);
static_assert(offsetof(path_spot, field_c) == 0xc);

}  // namespace nfs::ai
