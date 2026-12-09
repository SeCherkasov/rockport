#include "game/car/physics/rigidbody_dynamics.h"
#include "game/car/physics/rigidbody.h"
#if defined(__i386__)
#include "core/hook.h"
#endif

namespace nfs::car {
void NFS_THISCALL Detach_697050(void* self) {
    static_cast<RigidBody*>(self)->Detach();
}
// Keep the legacy symbol names at physical entries; accumulator ownership
// follows the force-at-point body, not those historical guessed names.
void NFS_THISCALL AddForce_697680(void* self, const float* vector) {
    static_cast<RigidBodyDynamics*>(self)->AddTorqueArgument(vector);
}
void NFS_THISCALL AddTorque_6976c0(void* self, const float* vector) {
    static_cast<RigidBodyDynamics*>(self)->AddLinearForceArgument(vector);
}
void NFS_THISCALL AddTorque_697700(void* self, const float* force, const float* point) {
    static_cast<RigidBodyDynamics*>(self)->AddAtArguments(force, point, false);
}
void NFS_THISCALL AddForceAt_6977f0(void* self, const float* force, const float* point) {
    static_cast<RigidBodyDynamics*>(self)->AddAtArguments(force, point, true);
}
}  // namespace nfs::car
namespace nfs::sweep47 {
void NFS_THISCALL RigidBody_Resolve(void* self, const float* force, const float* torque) {
    static_cast<car::RigidBodyDynamics*>(self)->AddForceAndTorqueArguments(force, torque);
}
}  // namespace nfs::sweep47

#if defined(__i386__)
NFS_BIND_CODE(0x00697050, nfs::car::Detach_697050);
NFS_DIAGNOSTIC_CODE(0x00697050, nfs::car::Detach_697050);
NFS_BIND_CODE(0x00697620, nfs::sweep47::RigidBody_Resolve);
NFS_DIAGNOSTIC_CODE(0x00697620, nfs::sweep47::RigidBody_Resolve);
NFS_BIND_CODE(0x00697680, nfs::car::AddForce_697680);
NFS_DIAGNOSTIC_CODE(0x00697680, nfs::car::AddForce_697680);
NFS_BIND_CODE(0x006976c0, nfs::car::AddTorque_6976c0);
NFS_DIAGNOSTIC_CODE(0x006976c0, nfs::car::AddTorque_6976c0);
NFS_BIND_CODE(0x00697700, nfs::car::AddTorque_697700);
NFS_DIAGNOSTIC_CODE(0x00697700, nfs::car::AddTorque_697700);
NFS_BIND_CODE(0x006977f0, nfs::car::AddForceAt_6977f0);
NFS_DIAGNOSTIC_CODE(0x006977f0, nfs::car::AddForceAt_6977f0);

#endif
