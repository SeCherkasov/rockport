#pragma once

#include "game/ai/vehicles/aivehicle.h"

namespace nfs::ai {

// Compatibility entry for AIVehicle::ProbeWorldSegment. 0x00408810 reads
// two three-float points from the stack and returns AL=0/1
// with ret 8. It overwrites incoming ECX before reading it; no object argument
// is needed. The x87 temporaries are consumed, not returned.
bool NFS_STDCALL AIVehicle_WorldCollision(const float* from, const float* to);

}  // namespace nfs::ai
