#include "game/car/physics/simple_body_frame.h"
#include "game/car/physics/simplerigidbody.h"
#if defined(__i386__)
#include "core/hook.h"
#endif

namespace nfs::car {
void NFS_THISCALL IntegrateBody_69a1d0(void* self, float timeStep) {
    SimpleRigidBodyFrameCycle(*static_cast<SimpleRigidBody*>(self))
        .IntegrateArgument(timeStep);
}
}
namespace nfs::math {
void NFS_THISCALL DampTwoTriples(void* self) {
    car::SimpleRigidBodyFrameCycle(*static_cast<car::SimpleRigidBody*>(self)).Damp();
}
}
#if defined(__i386__)
NFS_BIND_CODE(0x0069a1d0, nfs::car::IntegrateBody_69a1d0);
NFS_DIAGNOSTIC_CODE(0x0069a1d0, nfs::car::IntegrateBody_69a1d0);
NFS_BIND_CODE(0x0069a170, nfs::math::DampTwoTriples);
NFS_DIAGNOSTIC_CODE(0x0069a170, nfs::math::DampTwoTriples);

#endif
