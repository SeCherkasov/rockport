#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::math {

// Four-word rows are shared with the existing shape construction boundaries.
// Only xyz have geometric meaning here; the last word is copied, not interpreted.
struct __attribute__((may_alias)) BoxAxisRow {
    float x;
    float y;
    float z;
    unsigned unk_0c;
};
static_assert(sizeof(BoxAxisRow) == 0x10);

struct __attribute__((may_alias)) OrientedBox {
    BoxAxisRow centre;
    BoxAxisRow axes[3];
    BoxAxisRow scaledAxes[3];
    unsigned char unk_70[0x24];
    unsigned char kind;
    unsigned char unk_95[0xb];
    float halfExtents[3];
    unsigned unk_ac;

    // The six face axes are tested in native order 0,2,1 in each direction.
    // Other shape kinds retain the accepted general-dispatch tail boundary.
    __attribute__((naked, noipa))
    static bool NFS_THISCALL Overlaps(OrientedBox* first, OrientedBox* second);
};
static_assert(sizeof(OrientedBox) == 0xb0);
static_assert(alignof(OrientedBox) == 4);
static_assert(offsetof(OrientedBox, centre) == 0);
static_assert(offsetof(OrientedBox, axes) == 0x10);
static_assert(offsetof(OrientedBox, scaledAxes) == 0x40);
static_assert(offsetof(OrientedBox, kind) == 0x94);
static_assert(offsetof(OrientedBox, halfExtents) == 0xa0);

}  // namespace nfs::math
