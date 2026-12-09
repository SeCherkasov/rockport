#pragma once

#include "core/original.h"

namespace nfs::world {

// The network's active barriers classify the segments outside the start grid.
class RoadBarrierResolution final {
public:
    // 7889D0: ECX is held for crossing callbacks, no incoming stack words.
    static void NFS_THISCALL Resolve(void* network);
};

} // namespace nfs::world
