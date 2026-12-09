#include "game/car/physics/rigidbody.h"
#include "core/hook.h"

namespace nfs::car {
RigidBody* CreateRigidBody(RigidBodyParameters* parameters) {
    return RigidBody::CreateArgument(parameters);
}
}
NFS_BIND_CODE(0x006b7610, nfs::car::CreateRigidBody);
NFS_DIAGNOSTIC_CODE(0x006b7610, nfs::car::CreateRigidBody);
