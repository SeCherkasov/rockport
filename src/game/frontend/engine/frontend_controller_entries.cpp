#include "game/frontend/engine/frontend_controller.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::frontend {
void* NFS_THISCALL Construct_5168d0(void* self) {
    static_cast<FEController*>(self)->Initialize();
    return self;
}

void NFS_THISCALL Release_525740(void* self) {
    static_cast<FEController*>(self)->Destroy();
}

void CreateRegistry_5256d0() {
    FEController::EnsureCreated();
}
}  // namespace nfs::frontend

namespace nfs::sweep48 {
void* NFS_THISCALL Destroy_5424f0(void* self, int flags) {
    return static_cast<frontend::FEController*>(self)->Delete(
        static_cast<unsigned>(flags));
}

void ReleaseHolder_54ea40() {
    frontend::FEController::ReleaseCurrent();
}
}  // namespace nfs::sweep48

NFS_BIND_CODE(0x005168d0, nfs::frontend::Construct_5168d0);
NFS_DIAGNOSTIC_CODE(0x005168d0, nfs::frontend::Construct_5168d0);
NFS_BIND_CODE(0x00525740, nfs::frontend::Release_525740);
NFS_DIAGNOSTIC_CODE(0x00525740, nfs::frontend::Release_525740);
NFS_BIND_CODE(0x005424f0, nfs::sweep48::Destroy_5424f0);
NFS_DIAGNOSTIC_CODE(0x005424f0, nfs::sweep48::Destroy_5424f0);
NFS_BIND_CODE(0x005256d0, nfs::frontend::CreateRegistry_5256d0);
NFS_DIAGNOSTIC_CODE(0x005256d0, nfs::frontend::CreateRegistry_5256d0);
NFS_BIND_CODE(0x0054ea40, nfs::sweep48::ReleaseHolder_54ea40);
NFS_DIAGNOSTIC_CODE(0x0054ea40, nfs::sweep48::ReleaseHolder_54ea40);
