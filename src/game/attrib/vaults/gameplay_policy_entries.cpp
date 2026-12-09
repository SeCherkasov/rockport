#include "game/attrib/vaults/gameplay_manager.h"
#include "core/hook.h"

namespace nfs::race {
void NFS_THISCALL GManager_NotifyPursuitEnded(void* self, int flag) {
    static_cast<attrib::GameplayManager*>(self)->NotifyPursuitEnded(flag);
}
unsigned char CanPlaySMS_5ec040() {
    return attrib::GameplayManager::CanPlaySMS();
}
void NFS_THISCALL Empty_5f6050(void* self) {
    static_cast<attrib::GameplayManager*>(self)->Empty();
}
}
namespace nfs::attrib {
void NFS_THISCALL GManager_UpdatePursuit(void* self) {
    static_cast<GameplayManager*>(self)->UpdatePursuit();
}
void GManager_RefreshEngageTriggerIcons() {
    GameplayManager::RefreshEngageTriggerIcons();
}
}
namespace nfs::sweep27 {
void NFS_THISCALL GManager_RefreshSpeedTrapIcons(void* self) {
    static_cast<attrib::GameplayManager*>(self)->RefreshSpeedTrapIcons();
}
}
NFS_BIND_CODE(0x00602770, nfs::race::GManager_NotifyPursuitEnded);
NFS_DIAGNOSTIC_CODE(0x00602770, nfs::race::GManager_NotifyPursuitEnded);
NFS_BIND_CODE(0x005ec040, nfs::race::CanPlaySMS_5ec040);
NFS_DIAGNOSTIC_CODE(0x005ec040, nfs::race::CanPlaySMS_5ec040);
NFS_BIND_CODE(0x005f6050, nfs::race::Empty_5f6050);
NFS_DIAGNOSTIC_CODE(0x005f6050, nfs::race::Empty_5f6050);
NFS_BIND_CODE(0x006013f0, nfs::attrib::GManager_UpdatePursuit);
NFS_DIAGNOSTIC_CODE(0x006013f0, nfs::attrib::GManager_UpdatePursuit);
NFS_BIND_CODE(0x00602840, nfs::attrib::GManager_RefreshEngageTriggerIcons);
NFS_DIAGNOSTIC_CODE(0x00602840, nfs::attrib::GManager_RefreshEngageTriggerIcons);
NFS_BIND_CODE(0x005e9de0, nfs::sweep27::GManager_RefreshSpeedTrapIcons);
NFS_DIAGNOSTIC_CODE(0x005e9de0, nfs::sweep27::GManager_RefreshSpeedTrapIcons);
