#include "game/attrib/vaults/gameplay_manager.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::sweep27 {
void NFS_THISCALL GManager_SpawnAllLoadedSectionIcons(void* self) {
    static_cast<attrib::GameplayManager*>(self)->SpawnLoadedSectionIcons();
}
void NFS_THISCALL GManager_UpdateIconVisibility(void* self) {
    static_cast<attrib::GameplayManager*>(self)->UpdateIconVisibility();
}
}
namespace nfs::race {
void NFS_THISCALL RefreshZoneIcons_5ef640(void* self) {
    static_cast<attrib::GameplayManager*>(self)->RefreshZoneIcons();
}
void NFS_THISCALL RefreshIcons_5ef6d0(void* self) {
    static_cast<attrib::GameplayManager*>(self)->RefreshIcons();
}
void RespawnIcons_5f19d0() {
    attrib::GameplayManager::RespawnIcons();
}
}

NFS_BIND_CODE(0x005ede20, nfs::sweep27::GManager_SpawnAllLoadedSectionIcons);
NFS_DIAGNOSTIC_CODE(0x005ede20, nfs::sweep27::GManager_SpawnAllLoadedSectionIcons);
NFS_BIND_CODE(0x005fdae0, nfs::sweep27::GManager_UpdateIconVisibility);
NFS_DIAGNOSTIC_CODE(0x005fdae0, nfs::sweep27::GManager_UpdateIconVisibility);
NFS_BIND_CODE(0x005ef640, nfs::race::RefreshZoneIcons_5ef640);
NFS_DIAGNOSTIC_CODE(0x005ef640, nfs::race::RefreshZoneIcons_5ef640);
NFS_BIND_CODE(0x005ef6d0, nfs::race::RefreshIcons_5ef6d0);
NFS_DIAGNOSTIC_CODE(0x005ef6d0, nfs::race::RefreshIcons_5ef6d0);
NFS_BIND_CODE(0x005f19d0, nfs::race::RespawnIcons_5f19d0);
NFS_DIAGNOSTIC_CODE(0x005f19d0, nfs::race::RespawnIcons_5f19d0);

namespace nfs::memory {
void NFS_THISCALL GManager_SpawnSectionIcons(void* self, int section) {
    static_cast<attrib::GameplayManager*>(self)->SpawnSectionIcons(section);
}
void NFS_THISCALL GManager_UnspawnSectionIcons(void* self, int section) {
    static_cast<attrib::GameplayManager*>(self)->UnspawnSectionIcons(section);
}
}
NFS_BIND_CODE(0x005edef0, nfs::memory::GManager_SpawnSectionIcons);
NFS_DIAGNOSTIC_CODE(0x005edef0, nfs::memory::GManager_SpawnSectionIcons);
NFS_BIND_CODE(0x005e9f70, nfs::memory::GManager_UnspawnSectionIcons);
NFS_DIAGNOSTIC_CODE(0x005e9f70, nfs::memory::GManager_UnspawnSectionIcons);

namespace nfs::race {
void ShowSectionIcons_5eed60(int section, unsigned char spawn) {
    attrib::GameplayManager::ShowSectionIcons(section, spawn);
}
}
NFS_BIND_CODE(0x005eed60, nfs::race::ShowSectionIcons_5eed60);
NFS_DIAGNOSTIC_CODE(0x005eed60, nfs::race::ShowSectionIcons_5eed60);
