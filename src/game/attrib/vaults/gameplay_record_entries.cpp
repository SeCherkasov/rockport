#include "game/attrib/vaults/gameplay_manager.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::attrib {
void NFS_THISCALL GManager_FindBountySpawnPoints(void* self) {
    static_cast<GameplayManager*>(self)->FindBountySpawnPoints();
}
void NFS_THISCALL GManager_AllocateMilestones(void* self) {
    static_cast<GameplayManager*>(self)->AllocateMilestones();
}
void NFS_THISCALL GManager_ResetMilestones(void* self) {
    static_cast<GameplayManager*>(self)->ResetMilestones();
}
void NFS_THISCALL GManager_AllocateSpeedTraps(void* self) {
    static_cast<GameplayManager*>(self)->AllocateSpeedTraps();
}
void NFS_THISCALL GManager_ResetSpeedTraps(void* self) {
    static_cast<GameplayManager*>(self)->ResetSpeedTraps();
}
}  // namespace nfs::attrib

NFS_BIND_CODE(0x005f4ad0, nfs::attrib::GManager_FindBountySpawnPoints);
NFS_DIAGNOSTIC_CODE(0x005f4ad0, nfs::attrib::GManager_FindBountySpawnPoints);
NFS_BIND_CODE(0x005f4bf0, nfs::attrib::GManager_AllocateMilestones);
NFS_DIAGNOSTIC_CODE(0x005f4bf0, nfs::attrib::GManager_AllocateMilestones);
NFS_BIND_CODE(0x005f4d40, nfs::attrib::GManager_ResetMilestones);
NFS_DIAGNOSTIC_CODE(0x005f4d40, nfs::attrib::GManager_ResetMilestones);
NFS_BIND_CODE(0x005f4e50, nfs::attrib::GManager_AllocateSpeedTraps);
NFS_DIAGNOSTIC_CODE(0x005f4e50, nfs::attrib::GManager_AllocateSpeedTraps);
NFS_BIND_CODE(0x005f4fa0, nfs::attrib::GManager_ResetSpeedTraps);
NFS_DIAGNOSTIC_CODE(0x005f4fa0, nfs::attrib::GManager_ResetSpeedTraps);
