#include "game/attrib/vaults/gameplay_vault.h"

#include "core/hook.h"
#include "core/original.h"

namespace nfs::attrib {

void NFS_THISCALL UnloadVault_5ee0f0(void* self) {
    static_cast<GameplayVault*>(self)->Unload();
}

void NFS_THISCALL UnloadIfLoaded_5ef020(void* self) {
    static_cast<GameplayVault*>(self)->UnloadIfLoaded();
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x005ee0f0, nfs::attrib::UnloadVault_5ee0f0);
NFS_DIAGNOSTIC_CODE(0x005ee0f0, nfs::attrib::UnloadVault_5ee0f0);
NFS_BIND_CODE(0x005ef020, nfs::attrib::UnloadIfLoaded_5ef020);
NFS_DIAGNOSTIC_CODE(0x005ef020, nfs::attrib::UnloadIfLoaded_5ef020);
