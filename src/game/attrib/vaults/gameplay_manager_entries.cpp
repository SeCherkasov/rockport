#include "game/attrib/vaults/gameplay_manager.h"
#include "game/attrib/vaults/gameplay_vault.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/runtime/original_data/objects.h"

namespace nfs::attrib {
void NFS_THISCALL LoadCoreChunk_5f8080(void* self) {
    static_cast<GameplayManager*>(self)->LoadCoreChunk();
}
void NFS_THISCALL PreloadTransientVaults_5f7390(void* self, void* source) {
    static_cast<GameplayManager*>(self)->PreloadTransientVaults(source);
}
void NFS_THISCALL GameplayManager::LoadVaultEntry(GameplayManager* self, GameplayVault* vault) {
    self->LoadVault(vault);
}
}  // namespace nfs::attrib

namespace nfs::sweep27 {
void NFS_THISCALL GManager_BuildVaultTable(void* self, void* source) {
    static_cast<attrib::GameplayManager*>(self)->BuildVaultTable(
        static_cast<const attrib::VaultStreamHeader*>(source));
}
}  // namespace nfs::sweep27

namespace nfs::race {
void* NFS_THISCALL FindByName_5e3e60(void* self, const char* name) {
    return static_cast<attrib::GameplayManager*>(self)->FindVault(name);
}
}  // namespace nfs::race

NFS_BIND_CODE(0x005f8080, nfs::attrib::LoadCoreChunk_5f8080);
NFS_DIAGNOSTIC_CODE(0x005f8080, nfs::attrib::LoadCoreChunk_5f8080);
NFS_BIND_CODE(0x005f7390, nfs::attrib::PreloadTransientVaults_5f7390);
NFS_DIAGNOSTIC_CODE(0x005f7390, nfs::attrib::PreloadTransientVaults_5f7390);
NFS_BIND_CODE(0x005fa780, nfs::attrib::GameplayManager::LoadVaultEntry);
NFS_DIAGNOSTIC_CODE(0x005fa780, nfs::attrib::GameplayManager::LoadVaultEntry);
NFS_BIND_CODE(0x005e3d80, nfs::sweep27::GManager_BuildVaultTable);
NFS_DIAGNOSTIC_CODE(0x005e3d80, nfs::sweep27::GManager_BuildVaultTable);
NFS_BIND_CODE(0x005e3e60, nfs::race::FindByName_5e3e60);
NFS_DIAGNOSTIC_CODE(0x005e3e60, nfs::race::FindByName_5e3e60);

namespace nfs::attrib {
unsigned NFS_THISCALL GameplayManager::ReadMilestoneCount(const GameplayManager* owner) {
    static_assert(offsetof(GameplayManager, field_a4) == 0xa4);
    return owner->field_a4;
}
}  // namespace nfs::attrib
NFS_BIND_CODE(0x005dda40, nfs::attrib::GameplayManager::ReadMilestoneCount);
NFS_DIAGNOSTIC_CODE(0x005dda40, nfs::attrib::GameplayManager::ReadMilestoneCount);

namespace nfs::attrib {
unsigned NFS_THISCALL GameplayManager::ReadSpeedTrapCount(const GameplayManager* owner) {
    static_assert(offsetof(GameplayManager, field_ac) == 0xac);
    return owner->field_ac;
}
}  // namespace nfs::attrib
NFS_BIND_CODE(0x005ddac0, nfs::attrib::GameplayManager::ReadSpeedTrapCount);
NFS_DIAGNOSTIC_CODE(0x005ddac0, nfs::attrib::GameplayManager::ReadSpeedTrapCount);

namespace nfs::attrib {
const char* GameplayManager::NativeTypeName() {
    return reinterpret_cast<const char*>(NFS_AT(rdata_008A3AC4));
}
}  // namespace nfs::attrib

NFS_BIND_CODE(0x005f7360, nfs::attrib::GameplayManager::NativeTypeName);
NFS_DIAGNOSTIC_CODE(0x005f7360, nfs::attrib::GameplayManager::NativeTypeName);
