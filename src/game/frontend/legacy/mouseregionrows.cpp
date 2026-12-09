#include "game/frontend/screens/uieatraxscreen.h"
#include "core/hook.h"

namespace nfs::frontend {
void NFS_THISCALL BuildMouseRegionRows_5504f0(void* self) {
    static_cast<UIEATraxScreen*>(self)->BuildRows();
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x005504f0, nfs::frontend::BuildMouseRegionRows_5504f0);
NFS_DIAGNOSTIC_CODE(0x005504f0, nfs::frontend::BuildMouseRegionRows_5504f0);
