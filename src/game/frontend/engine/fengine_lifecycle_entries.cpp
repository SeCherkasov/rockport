#include "game/frontend/engine/fengine.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::frontend {
void* NFS_THISCALL ConstructScreen_5c12f0(void* self) {
    static_cast<FEngine*>(self)->Initialize();
    return self;
}

void NFS_THISCALL Unload_5bb620(void* self) {
    static_cast<FEngine*>(self)->Clear();
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005c12f0, nfs::frontend::ConstructScreen_5c12f0);
NFS_DIAGNOSTIC_CODE(0x005c12f0, nfs::frontend::ConstructScreen_5c12f0);
NFS_BIND_CODE(0x005bb620, nfs::frontend::Unload_5bb620);
NFS_DIAGNOSTIC_CODE(0x005bb620, nfs::frontend::Unload_5bb620);
NFS_BIND_CODE(0x005be5d0, nfs::frontend::FEngine::Destroy);
NFS_DIAGNOSTIC_CODE(0x005be5d0, nfs::frontend::FEngine::Destroy);
NFS_BIND_CODE(0x00516960, nfs::frontend::FEngine::DeleteEntry);
NFS_DIAGNOSTIC_CODE(0x00516960, nfs::frontend::FEngine::DeleteEntry);
