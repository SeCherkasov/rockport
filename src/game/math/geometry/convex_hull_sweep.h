#pragma once

namespace nfs::math {

using HullPointComparison = int(const void* left, const void* right);

// Sort and sweep one side of a planar hull in the caller's pointer array.
// Return the index of the last accepted point, as native 0x007385E0 does.
int SweepConvexHull2D(void* pointSlots, int count, HullPointComparison* compare);

}  // namespace nfs::math
