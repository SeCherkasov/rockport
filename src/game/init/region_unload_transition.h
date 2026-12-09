#pragma once

#include "core/original.h"

namespace nfs::init {

// Sequencing for existing track, region and flow objects. Their allocation
// and lifetime remain with the accepted owners.
class RegionUnloadTransition {
public:
    // Native selector is read from its original incoming cell after teardown.
    // Zero enters frontend loading; one prepares region loading; all other
    // words stop after teardown. The raw native EAX result is preserved.
    static unsigned Select(unsigned next);
    static unsigned NFS_THISCALL ToRegion(void* manager);

private:
    static void UnloadActiveWorld();
    static unsigned SnapshotAndArmRegion();
    static unsigned SnapshotMemoryAndReadScope();
};

}  // namespace nfs::init
