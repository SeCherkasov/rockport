#include "game/sim/activity.h"
#include "core/hook.h"

namespace nfs::sim {
void* NFS_THISCALL Sim_Activity_Activity(void* self, unsigned kind) {
    return SimActivity::Initialize(self, kind);
}
void NFS_THISCALL Sim_Activity_Destroy(void* self) {
    static_cast<SimActivity*>(self)->Destroy();
}
}  // namespace nfs::sim
NFS_BIND_CODE(0x006f94d0, nfs::sim::Sim_Activity_Activity);
NFS_DIAGNOSTIC_CODE(0x006f94d0, nfs::sim::Sim_Activity_Activity);
NFS_BIND_CODE(0x006f82f0, nfs::sim::Sim_Activity_Destroy);
NFS_DIAGNOSTIC_CODE(0x006f82f0, nfs::sim::Sim_Activity_Destroy);

namespace nfs::sim {

__attribute__((naked, noipa)) void NFS_THISCALL
OnActivityAttached(SimActivity*, unsigned) { asm volatile("ret $4"); }

__attribute__((naked, noipa)) void NFS_THISCALL
OnActivityDetached(SimActivity*, unsigned) { asm volatile("ret $4"); }

template <unsigned Offset>
void* NFS_THISCALL DeleteSimActivityFromInterface(void* face, unsigned flags) {
    return SimActivity::Delete(static_cast<char*>(face) - Offset, flags);
}
}  // namespace nfs::sim

NFS_BIND_CODE(0x00402920, nfs::sim::OnActivityAttached);
NFS_DIAGNOSTIC_CODE(0x00402920, nfs::sim::OnActivityAttached);
NFS_BIND_CODE(0x00402930, nfs::sim::OnActivityDetached);
NFS_DIAGNOSTIC_CODE(0x00402930, nfs::sim::OnActivityDetached);

NFS_BIND_CODE(0x006f83b0, nfs::sim::DeleteSimActivityFromInterface<0x08u>);
NFS_DIAGNOSTIC_CODE(0x006f83b0, nfs::sim::DeleteSimActivityFromInterface<0x08u>);
NFS_BIND_CODE(0x006f83c0, nfs::sim::DeleteSimActivityFromInterface<0x2cu>);
NFS_DIAGNOSTIC_CODE(0x006f83c0, nfs::sim::DeleteSimActivityFromInterface<0x2cu>);
NFS_BIND_CODE(0x006f83d0, nfs::sim::DeleteSimActivityFromInterface<0x38u>);
NFS_DIAGNOSTIC_CODE(0x006f83d0, nfs::sim::DeleteSimActivityFromInterface<0x38u>);
