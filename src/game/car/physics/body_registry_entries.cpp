#include "game/car/physics/body_registry.h"

#include "core/hook.h"
#include "core/original.h"

namespace nfs::car {
void* RigidBody_Get(unsigned index) {
    return PhysicsBodyRegistry::Rigid().InterfaceAt(index);
}
void* SimpleRigidBody_Get(unsigned index) {
    return PhysicsBodyRegistry::Simple().InterfaceAt(index);
}
int FindFreeRigidBody_68ba50() {
    return PhysicsBodyRegistry::Rigid().FirstFreeIndex();
}
int FindFreeSimpleRigidBody_68bc00() {
    return PhysicsBodyRegistry::Simple().FirstFreeIndex();
}
}  // namespace nfs::car

NFS_BIND_CODE(0x0068ba30, nfs::car::RigidBody_Get);
NFS_DIAGNOSTIC_CODE(0x0068ba30, nfs::car::RigidBody_Get);
NFS_BIND_CODE(0x0068bbe0, nfs::car::SimpleRigidBody_Get);
NFS_DIAGNOSTIC_CODE(0x0068bbe0, nfs::car::SimpleRigidBody_Get);
NFS_BIND_CODE(0x0068ba50, nfs::car::FindFreeRigidBody_68ba50);
NFS_DIAGNOSTIC_CODE(0x0068ba50, nfs::car::FindFreeRigidBody_68ba50);
NFS_BIND_CODE(0x0068bc00, nfs::car::FindFreeSimpleRigidBody_68bc00);
NFS_DIAGNOSTIC_CODE(0x0068bc00, nfs::car::FindFreeSimpleRigidBody_68bc00);
