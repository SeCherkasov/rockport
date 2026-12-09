#include "game/attrib/vaults/gameplay_manager.h"

#include "core/hook.h"
#include "core/original.h"

namespace nfs::attrib {

void NFS_THISCALL GManager_ResetMilestoneTrackingInfo(void* self) {
    static_cast<GameplayManager*>(self)->ResetMilestoneTracking();
}

void NFS_THISCALL RefreshEntryRefs_5f18a0(void* self) {
    static_cast<GameplayManager*>(self)->RefreshEntryRefs();
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x005f62f0, nfs::attrib::GManager_ResetMilestoneTrackingInfo);
NFS_DIAGNOSTIC_CODE(0x005f62f0, nfs::attrib::GManager_ResetMilestoneTrackingInfo);
NFS_BIND_CODE(0x005f18a0, nfs::attrib::RefreshEntryRefs_5f18a0);
NFS_DIAGNOSTIC_CODE(0x005f18a0, nfs::attrib::RefreshEntryRefs_5f18a0);
