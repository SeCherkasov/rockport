#include "game/attrib/vaults/gameplay_vault.h"

#include "core/hook.h"
#include "core/original.h"

namespace nfs::attrib {

unsigned NFS_THISCALL GVault_LoadResident(void* self, unsigned base) {
    return static_cast<GameplayVault*>(self)->LoadResident(reinterpret_cast<void*>(base));
}

void NFS_THISCALL GVault_PreloadTransient(void* self, unsigned char* base, void* carried) {
    static_cast<GameplayVault*>(self)->PreloadTransient(base, reinterpret_cast<unsigned>(carried));
}

unsigned NFS_THISCALL LoadVaultSpans_5fa5e0(void* self, void* binaryData, void* imageData) {
    return static_cast<GameplayVault*>(self)->LoadSpans(binaryData, imageData);
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x005f65f0, nfs::attrib::GVault_LoadResident);
NFS_DIAGNOSTIC_CODE(0x005f65f0, nfs::attrib::GVault_LoadResident);
NFS_BIND_CODE(0x005f66d0, nfs::attrib::GVault_PreloadTransient);
NFS_DIAGNOSTIC_CODE(0x005f66d0, nfs::attrib::GVault_PreloadTransient);
NFS_BIND_CODE(0x005fa5e0, nfs::attrib::LoadVaultSpans_5fa5e0);
NFS_DIAGNOSTIC_CODE(0x005fa5e0, nfs::attrib::LoadVaultSpans_5fa5e0);
