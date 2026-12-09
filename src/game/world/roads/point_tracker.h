#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::world {

// Witnessed tracked-position state; no pool allocation extent is implied.
struct PointTracker {
    volatile float x;
    volatile float y;
    void* volatile boundary;
    volatile float radius;

    // Borrow the original point/manager/slack words, retaining late reads.
    static bool NFS_THISCALL RefreshArguments(
        PointTracker* self, const volatile unsigned* arguments);
};

static_assert(offsetof(PointTracker, x) == 0);
static_assert(offsetof(PointTracker, y) == 4);
static_assert(offsetof(PointTracker, boundary) == 8);
static_assert(offsetof(PointTracker, radius) == 0xc);

bool NFS_THISCALL Refresh_72c6b0(PointTracker* self, const float* point,
                               void* manager, float slack);

} // namespace nfs::world
