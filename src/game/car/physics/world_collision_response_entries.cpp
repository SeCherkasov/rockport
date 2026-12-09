#include "game/car/physics/world_collision_response.h"
#include "game/car/physics/rigidbody.h"
#include "core/hook.h"

namespace nfs::math {
char NFS_THISCALL RigidBody_OnWCollide(void* self, void* source, void* message, void* owner) {
    auto* const body = reinterpret_cast<car::RigidBody*>(static_cast<unsigned char*>(self) - 0x64);
    return car::WorldCollisionResponse(*body).HandleArguments(
        static_cast<car::WorldCollisionContact*>(source), message, owner);
}
}
NFS_BIND_CODE(0x00699b50, nfs::math::RigidBody_OnWCollide);
NFS_DIAGNOSTIC_CODE(0x00699b50, nfs::math::RigidBody_OnWCollide);
