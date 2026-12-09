#include "game/frontend/resources/hud_resource_manager.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::frontend::hud_columns_entries {
void NFS_THISCALL Begin(HudResourceManager* self) {
    self->BeginColumnLoad();
}
void NFS_THISCALL Apply(HudResourceManager* self) {
    self->ApplyColumns();
}
}

namespace nfs::frontend {
void HudResourceManager::CompleteHudPackage(void* context) {
    static_cast<HudResourceManager*>(context)->BeginColumnLoad();
}
}

NFS_BIND_CODE(0x00595cc0, nfs::frontend::hud_columns_entries::Begin);
NFS_DIAGNOSTIC_CODE(0x00595cc0, nfs::frontend::hud_columns_entries::Begin);
NFS_BIND_CODE(0x0058c930, nfs::frontend::hud_columns_entries::Apply);
NFS_DIAGNOSTIC_CODE(0x0058c930, nfs::frontend::hud_columns_entries::Apply);
NFS_BIND_CODE(0x0059d450, nfs::frontend::HudResourceManager::CompleteHudPackage);
NFS_DIAGNOSTIC_CODE(0x0059d450, nfs::frontend::HudResourceManager::CompleteHudPackage);
NFS_BIND_CODE(0x00594a80, nfs::frontend::HudResourceManager::CompleteHudColumns);
NFS_DIAGNOSTIC_CODE(0x00594a80, nfs::frontend::HudResourceManager::CompleteHudColumns);
