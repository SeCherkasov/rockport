#include "game/car/physics/rigidbody_collisions.h"
#include "game/car/physics/rigidbody.h"
#include "core/hook.h"

namespace nfs::car {
void NFS_THISCALL CollideWorld_6bb4d0(void* self, float timeStep) {
    RigidBodyCollisions(*static_cast<RigidBody*>(self)).CollideWorldArgument(timeStep);
}
void NFS_THISCALL CollideInstances_699cc0(void* self, unsigned) {
    RigidBodyCollisions(*static_cast<RigidBody*>(self)).CollideInstances();
}
void NFS_THISCALL CollideInstances_6baca0(void* self, unsigned timeStepWord) {
    RigidBodyCollisions(*static_cast<RigidBody*>(self)).DispatchInstances(timeStepWord);
}
}
NFS_BIND_CODE(0x006bb4d0, nfs::car::CollideWorld_6bb4d0);
NFS_DIAGNOSTIC_CODE(0x006bb4d0, nfs::car::CollideWorld_6bb4d0);
NFS_BIND_CODE(0x00699cc0, nfs::car::CollideInstances_699cc0);
NFS_DIAGNOSTIC_CODE(0x00699cc0, nfs::car::CollideInstances_699cc0);
NFS_BIND_CODE(0x006baca0, nfs::car::CollideInstances_6baca0);
NFS_DIAGNOSTIC_CODE(0x006baca0, nfs::car::CollideInstances_6baca0);
