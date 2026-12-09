#include "game/frontend/packages/fepackage.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::straight {
void* NFS_THISCALL Construct_5bc240(void* self) {
    static_cast<frontend::FEPackage*>(self)->Initialize();
    return self;
}
}  // namespace nfs::straight

namespace nfs::frontend {
bool NFS_THISCALL Startup_5bc4d0(void* self, void* reader) {
    return static_cast<FEPackage*>(self)->Startup(reader);
}

void NFS_THISCALL ConnectObjectResources_5b87e0(void* self) {
    static_cast<FEPackage*>(self)->ConnectObjectResources();
}

void NFS_THISCALL BuildMouseStates_5b88f0(void* self) {
    static_cast<FEPackage*>(self)->BuildMouseStates();
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x005bc240, nfs::straight::Construct_5bc240);
NFS_DIAGNOSTIC_CODE(0x005bc240, nfs::straight::Construct_5bc240);
NFS_BIND_CODE(0x005bc310, nfs::frontend::FEPackage::Destroy);
NFS_DIAGNOSTIC_CODE(0x005bc310, nfs::frontend::FEPackage::Destroy);
NFS_BIND_CODE(0x005bec70, nfs::frontend::FEPackage::DeleteEntry);
NFS_DIAGNOSTIC_CODE(0x005bec70, nfs::frontend::FEPackage::DeleteEntry);
NFS_BIND_CODE(0x005bc4d0, nfs::frontend::Startup_5bc4d0);
NFS_DIAGNOSTIC_CODE(0x005bc4d0, nfs::frontend::Startup_5bc4d0);
NFS_BIND_CODE(0x005b87e0, nfs::frontend::ConnectObjectResources_5b87e0);
NFS_DIAGNOSTIC_CODE(0x005b87e0, nfs::frontend::ConnectObjectResources_5b87e0);
NFS_BIND_CODE(0x005b88f0, nfs::frontend::BuildMouseStates_5b88f0);
NFS_DIAGNOSTIC_CODE(0x005b88f0, nfs::frontend::BuildMouseStates_5b88f0);
