#include "core/hook.h"
#include "core/original.h"

// A byte copy of Reset_7698f0 (world/world2leaves.cpp) in zPhysics.obj,
// registered against it; nothing refers to the copy.

namespace nfs::world {

// world/world2leaves.cpp.
void NFS_THISCALL Reset_7698f0(void* self);

}  // namespace nfs::world

// 0x00694E10, 14 bytes: +0 zero, +4 -1.
NFS_BIND_CODE(0x00694e10, nfs::world::Reset_7698f0);
NFS_DIAGNOSTIC_CODE(0x00694e10, nfs::world::Reset_7698f0);
