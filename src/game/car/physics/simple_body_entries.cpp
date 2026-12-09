#include "game/car/lifecycle/interface_deletion.h"
#include "game/car/physics/simplerigidbody.h"

#include "core/hook.h"

namespace nfs::car {
void NFS_THISCALL Destroy_6b6570(void* self) {
    static_cast<SimpleRigidBody*>(self)->Destroy();
}
void* Create_6b79c0(void* parameters) {
    return SimpleRigidBody::CreateArgument(parameters);
}

void* NFS_THISCALL DeleteSimpleRigidBody(void* self, unsigned flags) {
    return static_cast<SimpleRigidBody*>(self)->Delete(flags);
}

}  // namespace nfs::car

NFS_BIND_CODE(0x006b6570, nfs::car::Destroy_6b6570);
NFS_DIAGNOSTIC_CODE(0x006b6570, nfs::car::Destroy_6b6570);
NFS_BIND_CODE(0x006b79c0, nfs::car::Create_6b79c0);
NFS_DIAGNOSTIC_CODE(0x006b79c0, nfs::car::Create_6b79c0);
NFS_BIND_CODE(0x006b7aa0, nfs::car::DeleteSimpleRigidBody);
NFS_DIAGNOSTIC_CODE(0x006b7aa0, nfs::car::DeleteSimpleRigidBody);

NFS_BIND_CODE(0x006b6230, nfs::car::DeleteFromInterface<0x08u, &nfs::car::DeleteSimpleRigidBody>);
NFS_DIAGNOSTIC_CODE(0x006b6230, nfs::car::DeleteFromInterface<0x08u, &nfs::car::DeleteSimpleRigidBody>);
NFS_BIND_CODE(0x006b6240, nfs::car::DeleteFromInterface<0x48u, &nfs::car::DeleteSimpleRigidBody>);
NFS_DIAGNOSTIC_CODE(0x006b6240, nfs::car::DeleteFromInterface<0x48u, &nfs::car::DeleteSimpleRigidBody>);
NFS_BIND_CODE(0x006b6250, nfs::car::DeleteFromInterface<0x50u, &nfs::car::DeleteSimpleRigidBody>);
NFS_DIAGNOSTIC_CODE(0x006b6250, nfs::car::DeleteFromInterface<0x50u, &nfs::car::DeleteSimpleRigidBody>);
