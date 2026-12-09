#pragma once

#include "core/original.h"
#include "game/math/calculation.h"
#include <cstddef>

namespace nfs::car {

// Only the borrowed RPM interface prefix at EngineDragster +0x54 is known.
// Values return through physical ST0; Current stays wide for its first test.
struct DragsterRpmTrack;
struct DragsterRpmTrackTable {
    void* unk_00;
    math::Calculation NFS_THISCALL (*current)(DragsterRpmTrack*);
    math::Calculation NFS_THISCALL (*minimum)(DragsterRpmTrack*);
    math::Calculation NFS_THISCALL (*maximum)(DragsterRpmTrack*);
};
struct __attribute__((may_alias)) DragsterRpmTrack {
    DragsterRpmTrackTable* volatile table;
    math::Calculation Current() { return table->current(this); }
    math::Calculation Minimum() { return table->minimum(this); }
    math::Calculation Maximum() { return table->maximum(this); }
};
#if defined(__i386__)
static_assert(offsetof(DragsterRpmTrackTable, current) == 4);
#endif
#if defined(__i386__)
static_assert(offsetof(DragsterRpmTrackTable, minimum) == 8);
#endif
#if defined(__i386__)
static_assert(offsetof(DragsterRpmTrackTable, maximum) == 0xc);
#endif
#if defined(__i386__)
static_assert(sizeof(DragsterRpmTrack) == 4);
#endif

}  // namespace nfs::car
