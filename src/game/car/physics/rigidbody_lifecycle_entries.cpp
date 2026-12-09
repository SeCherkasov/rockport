#include "game/car/lifecycle/interface_deletion.h"
#include "game/car/physics/rigidbody.h"
#include "core/hook.h"

namespace nfs::car {

// Retail defaults in native interface tables. Keep their exact stack return.
__attribute__((naked, noipa)) void NFS_THISCALL RigidBodyDebug(RigidBody*) {
    asm volatile("ret");
}
__attribute__((naked, noipa)) void NFS_THISCALL RigidBodySimulationTick(RigidBody*, unsigned) {
    asm volatile("ret $4");
}
__attribute__((naked, noipa)) void NFS_THISCALL RigidBodyDebugDraw(RigidBody*) {
    asm volatile("ret");
}

void* NFS_THISCALL Construct_6b59f0(void* self, void* parameters, void* configuration) {
    return static_cast<RigidBody*>(self)->InitializeArguments(parameters, configuration);
}
void NFS_THISCALL Destruct_6b7720(void* self) {
    static_cast<RigidBody*>(self)->Destroy();
}

void* NFS_THISCALL DeleteRigidBody(void* self, unsigned flags) {
    return static_cast<RigidBody*>(self)->Delete(flags);
}

}  // namespace nfs::car

NFS_BIND_CODE(0x006b59f0, nfs::car::Construct_6b59f0);
NFS_DIAGNOSTIC_CODE(0x006b59f0, nfs::car::Construct_6b59f0);
NFS_BIND_CODE(0x006b7720, nfs::car::Destruct_6b7720);
NFS_DIAGNOSTIC_CODE(0x006b7720, nfs::car::Destruct_6b7720);
NFS_BIND_CODE(0x006b9390, nfs::car::DeleteRigidBody);
NFS_DIAGNOSTIC_CODE(0x006b9390, nfs::car::DeleteRigidBody);

NFS_BIND_CODE(0x006b5fc0, nfs::car::DeleteFromInterface<0x08u, &nfs::car::DeleteRigidBody>);
NFS_DIAGNOSTIC_CODE(0x006b5fc0, nfs::car::DeleteFromInterface<0x08u, &nfs::car::DeleteRigidBody>);
NFS_BIND_CODE(0x006b5fd0, nfs::car::DeleteFromInterface<0x48u, &nfs::car::DeleteRigidBody>);
NFS_DIAGNOSTIC_CODE(0x006b5fd0, nfs::car::DeleteFromInterface<0x48u, &nfs::car::DeleteRigidBody>);
NFS_BIND_CODE(0x006b5fe0, nfs::car::DeleteFromInterface<0x50u, &nfs::car::DeleteRigidBody>);
NFS_DIAGNOSTIC_CODE(0x006b5fe0, nfs::car::DeleteFromInterface<0x50u, &nfs::car::DeleteRigidBody>);
NFS_BIND_CODE(0x006b5ff0, nfs::car::DeleteFromInterface<0x58u, &nfs::car::DeleteRigidBody>);
NFS_DIAGNOSTIC_CODE(0x006b5ff0, nfs::car::DeleteFromInterface<0x58u, &nfs::car::DeleteRigidBody>);
NFS_BIND_CODE(0x006b6000, nfs::car::DeleteFromInterface<0x68u, &nfs::car::DeleteRigidBody>);
NFS_DIAGNOSTIC_CODE(0x006b6000, nfs::car::DeleteFromInterface<0x68u, &nfs::car::DeleteRigidBody>);

NFS_BIND_CODE(0x0068b9d0, nfs::car::RigidBodyDebug);
NFS_DIAGNOSTIC_CODE(0x0068b9d0, nfs::car::RigidBodyDebug);
NFS_BIND_CODE(0x0068ba10, nfs::car::RigidBodySimulationTick);
NFS_DIAGNOSTIC_CODE(0x0068ba10, nfs::car::RigidBodySimulationTick);
NFS_BIND_CODE(0x0068ba20, nfs::car::RigidBodyDebugDraw);
NFS_DIAGNOSTIC_CODE(0x0068ba20, nfs::car::RigidBodyDebugDraw);
