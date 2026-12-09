#include "game/car/physics/collision_frame_dynamics.h"
#include "game/car/physics/inertia_tensor.h"
#if defined(__i386__)
#include "core/hook.h"
#endif

namespace nfs::car {
void NFS_THISCALL BuildInverseWorldTensor(void* self, void* basis, float* output) {
    static_cast<InertiaTensor*>(self)->BuildWorldInverseArguments(basis, output);
}
void NFS_THISCALL CalculateContactArm(void* self, const float* point, float* output) {
    CollisionFrameDynamics(*static_cast<CollisionFrame*>(self))
        .ContactArmArguments(point, output);
}
void NFS_THISCALL ApplyContactImpulse(void* self, const float* impulse,
    const float* arm, const void* tensor, float* linear, float* angular) {
    CollisionFrameDynamics(*static_cast<CollisionFrame*>(self))
        .ApplyImpulseArguments(impulse, arm, tensor, linear, angular);
}
int NFS_THISCALL ProjectContactImpulse(const float* self, const float* velocity,
    float distance, const float* normal, float* output) {
    return reinterpret_cast<const ContactLimits*>(self)
        ->ProjectArguments(velocity, distance, normal, output);
}
}
#if defined(__i386__)
NFS_BIND_CODE(0x00486bd0, nfs::car::BuildInverseWorldTensor);
NFS_DIAGNOSTIC_CODE(0x00486bd0, nfs::car::BuildInverseWorldTensor);
NFS_BIND_CODE(0x00486da0, nfs::car::ApplyContactImpulse);
NFS_DIAGNOSTIC_CODE(0x00486da0, nfs::car::ApplyContactImpulse);
NFS_BIND_CODE(0x00486e30, nfs::car::CalculateContactArm);
NFS_DIAGNOSTIC_CODE(0x00486e30, nfs::car::CalculateContactArm);
NFS_BIND_CODE(0x004886f0, nfs::car::ProjectContactImpulse);
NFS_DIAGNOSTIC_CODE(0x004886f0, nfs::car::ProjectContactImpulse);

#endif
