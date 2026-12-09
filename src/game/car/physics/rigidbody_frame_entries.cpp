#include "game/car/physics/rigidbody_frame.h"
#include "game/car/physics/rigidbody.h"
#if defined(__i386__)
#include "core/hook.h"
#endif

namespace nfs::car {
void NFS_THISCALL Advance_6a7050(void* self, unsigned word) {
    RigidBodyFrameCycle(*static_cast<RigidBody*>(self)).BeginFrameArgument(word);
}
#if defined(__i386__)
void NFS_THISCALL EndFrame_6bb770(void* self, float timeStep) {
    RigidBodyFrameCycle(*static_cast<RigidBody*>(self)).EndFrameArgument(timeStep);
}
#endif
void NFS_THISCALL RigidBody_DoDrag(void* self) {
    RigidBodyFrameCycle(*static_cast<RigidBody*>(self)).ApplyDrag();
}
void NFS_THISCALL IntegrateRigidBody(void* self, float timeStep) {
    RigidBodyFrameCycle(*static_cast<RigidBody*>(self)).IntegrateArgument(timeStep);
}
}
#if defined(__i386__)
NFS_BIND_CODE(0x006a7050, nfs::car::Advance_6a7050);
NFS_DIAGNOSTIC_CODE(0x006a7050, nfs::car::Advance_6a7050);
NFS_BIND_CODE(0x006bb770, nfs::car::EndFrame_6bb770);
NFS_DIAGNOSTIC_CODE(0x006bb770, nfs::car::EndFrame_6bb770);
NFS_BIND_CODE(0x006972d0, nfs::car::RigidBody_DoDrag);
NFS_DIAGNOSTIC_CODE(0x006972d0, nfs::car::RigidBody_DoDrag);
NFS_BIND_CODE(0x006978f0, nfs::car::IntegrateRigidBody);
NFS_DIAGNOSTIC_CODE(0x006978f0, nfs::car::IntegrateRigidBody);
#endif
