#include "game/car/physics/rigidbody_primitives.h"
#include "core/hook.h"

namespace nfs::car {
RigidBodyPrimitive* NFS_THISCALL InitializePrimitive(RigidBodyPrimitive* self,
    const float* dimensions, const float* offset, const unsigned* surface,
    unsigned kind, const unsigned* orientation, unsigned flags,
    const unsigned* context) {
    return self->InitializeArguments(dimensions, offset, surface, kind,
                                     orientation, flags, context);
}
bool NFS_THISCALL SetCollision_68b8b0(void* self, void* body, void* geometry) {
    return static_cast<RigidBodyPrimitive*>(self)->SetCollisionArguments(body, geometry);
}
unsigned NFS_THISCALL AddPrimitive(RigidBodyPrimitiveList* self,
    const float* dimensions, const float* offset, const unsigned* surface,
    unsigned kind, const unsigned* orientation, unsigned flags,
    const unsigned* context) {
    return self->AddArguments(dimensions, offset, surface, kind,
                              orientation, flags, context);
}
void NFS_THISCALL ClearNodes_6b0b80(void* self) {
    static_cast<RigidBodyPrimitiveList*>(self)->Clear();
}
void NFS_THISCALL Relay_6b18b0(void* self) {
    static_cast<RigidBodyPrimitiveList*>(self)->Clear();
}
}  // namespace nfs::car

NFS_BIND_CODE(0x006969c0, nfs::car::InitializePrimitive);
NFS_DIAGNOSTIC_CODE(0x006969c0, nfs::car::InitializePrimitive);
NFS_BIND_CODE(0x0068b8b0, nfs::car::SetCollision_68b8b0);
NFS_DIAGNOSTIC_CODE(0x0068b8b0, nfs::car::SetCollision_68b8b0);
NFS_BIND_CODE(0x00696c90, nfs::car::AddPrimitive);
NFS_DIAGNOSTIC_CODE(0x00696c90, nfs::car::AddPrimitive);
NFS_BIND_CODE(0x006b0b80, nfs::car::ClearNodes_6b0b80);
NFS_DIAGNOSTIC_CODE(0x006b0b80, nfs::car::ClearNodes_6b0b80);
NFS_BIND_CODE(0x006b0bc0, nfs::car::ClearNodes_6b0b80);
NFS_DIAGNOSTIC_CODE(0x006b0bc0, nfs::car::ClearNodes_6b0b80);
NFS_BIND_CODE(0x006b18b0, nfs::car::Relay_6b18b0);
NFS_DIAGNOSTIC_CODE(0x006b18b0, nfs::car::Relay_6b18b0);
