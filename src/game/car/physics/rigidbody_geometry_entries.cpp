#include "game/car/physics/rigidbody_geometry.h"
#include "game/car/physics/rigidbody.h"
#include "core/hook.h"

namespace nfs::car {
unsigned NFS_THISCALL AddCollisionSphere_699e50(void* self, unsigned radius,
    unsigned frame, unsigned surface, unsigned flags, unsigned context) {
    return RigidBodyGeometry(*static_cast<RigidBody*>(self)).AddSphere(
        radius, frame, surface, flags, context);
}
bool NFS_THISCALL CanCollideWith_69b740(void* self, void* other) {
    return BodyCollisionRules::CanCollide(*static_cast<RigidBody*>(self),
                                         *static_cast<RigidBody*>(other));
}
void NFS_THISCALL CreateGeometries_6a6e30(void* self) {
    RigidBodyGeometry(*static_cast<RigidBody*>(self)).Create();
}
}
namespace nfs::sweep47 {
bool NFS_THISCALL RigidBody_AddCollisionBox(void* self, const float* dimensions,
    unsigned frame, unsigned surface, unsigned name, unsigned flags, unsigned context) {
    return car::RigidBodyGeometry(*static_cast<car::RigidBody*>(self)).AddBox(
        dimensions, frame, surface, name, flags, context);
}
}
NFS_BIND_CODE(0x00699e50, nfs::car::AddCollisionSphere_699e50);
NFS_DIAGNOSTIC_CODE(0x00699e50, nfs::car::AddCollisionSphere_699e50);
NFS_BIND_CODE(0x00699ea0, nfs::sweep47::RigidBody_AddCollisionBox);
NFS_DIAGNOSTIC_CODE(0x00699ea0, nfs::sweep47::RigidBody_AddCollisionBox);
NFS_BIND_CODE(0x0069b740, nfs::car::CanCollideWith_69b740);
NFS_DIAGNOSTIC_CODE(0x0069b740, nfs::car::CanCollideWith_69b740);
NFS_BIND_CODE(0x006a6e30, nfs::car::CreateGeometries_6a6e30);
NFS_DIAGNOSTIC_CODE(0x006a6e30, nfs::car::CreateGeometries_6a6e30);
