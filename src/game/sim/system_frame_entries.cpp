#include "game/sim/system.h"

#include "core/hook.h"

namespace nfs::sim {
// Both native entries are cdecl with no incoming stack words and bare RET.
// The callback identity remains 6f6eb0, including when posted through 6cb560.
void UpdateCurrentFrame() { SimSystem::UpdateCurrent(); }
void DispatchCurrentFrame() { SimSystem::DispatchFrame(); }
}
NFS_BIND_CODE(0x006f6eb0, nfs::sim::UpdateCurrentFrame);
NFS_DIAGNOSTIC_CODE(0x006f6eb0, nfs::sim::UpdateCurrentFrame);
NFS_BIND_CODE(0x006f6ec0, nfs::sim::DispatchCurrentFrame);
NFS_DIAGNOSTIC_CODE(0x006f6ec0, nfs::sim::DispatchCurrentFrame);
