#include "game/attrib/vaults/gameplay_manager.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::race {

void NFS_THISCALL GManager_PreBeginGameplay(void* self) {
    static_cast<attrib::GameplayManager*>(self)->PreBeginGameplay();
}
void NFS_THISCALL StartActivities_5f9e70(void*) {
    attrib::GameplayManager::StartActivities();
}
void NFS_THISCALL ServicePending_5fdd60(void* self) {
    static_cast<attrib::GameplayManager*>(self)->ServicePendingCharacters();
}
void NFS_THISCALL UnspawnUseless_5eefa0(void* self) {
    static_cast<attrib::GameplayManager*>(self)->UnspawnUselessCharacters();
}
void NFS_THISCALL UnspawnAllCharacters_5eed90(void* self) {
    static_cast<attrib::GameplayManager*>(self)->UnspawnAllCharacters();
}

}  // namespace nfs::race

NFS_BIND_CODE(0x006035f0, nfs::race::GManager_PreBeginGameplay);
NFS_DIAGNOSTIC_CODE(0x006035f0, nfs::race::GManager_PreBeginGameplay);
NFS_BIND_CODE(0x005f9e70, nfs::race::StartActivities_5f9e70);
NFS_DIAGNOSTIC_CODE(0x005f9e70, nfs::race::StartActivities_5f9e70);
NFS_BIND_CODE(0x005fdd60, nfs::race::ServicePending_5fdd60);
NFS_DIAGNOSTIC_CODE(0x005fdd60, nfs::race::ServicePending_5fdd60);
NFS_BIND_CODE(0x005eefa0, nfs::race::UnspawnUseless_5eefa0);
NFS_DIAGNOSTIC_CODE(0x005eefa0, nfs::race::UnspawnUseless_5eefa0);
NFS_BIND_CODE(0x005eed90, nfs::race::UnspawnAllCharacters_5eed90);
NFS_DIAGNOSTIC_CODE(0x005eed90, nfs::race::UnspawnAllCharacters_5eed90);
