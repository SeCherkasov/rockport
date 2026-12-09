#pragma once

#include "core/original.h"

namespace nfs::world {

struct WRoadNav;

class RoadNavPlacement final {
public:
    // Four original words; index/keep stay full words at the physical boundary.
    static void NFS_THISCALL Place(WRoadNav* navigator, unsigned index,
                                  const float* point, const float* reference,
                                  unsigned keep);

private:
    static void NFS_STDCALL PlaceArguments(WRoadNav* navigator,
                                         volatile unsigned* words);
};

} // namespace nfs::world
