#include "game/car/physics/collision_frame.h"
#if defined(__i386__)
#include "core/hook.h"
#endif

namespace nfs::car {
unsigned NFS_THISCALL SetCollisionInertiaScale(void* self, const unsigned* values) {
    return static_cast<CollisionFrame*>(self)->SetInertiaScale(values);
}
unsigned NFS_THISCALL SetCollisionMass(void* self, float value) {
    return static_cast<CollisionFrame*>(self)->SetMassArgument(value);
}
unsigned NFS_THISCALL SetCollisionLocalCenter(void* self, const unsigned* values) {
    return static_cast<CollisionFrame*>(self)->SetLocalCenter(values);
}
unsigned NFS_THISCALL SetCollisionWorldOrigin(void* self, const unsigned* values) {
    return static_cast<CollisionFrame*>(self)->SetWorldOrigin(values);
}
unsigned NFS_THISCALL SetCollisionInertiaDiagonal(void* self, const unsigned* values) {
    return static_cast<CollisionFrame*>(self)->SetInertiaDiagonal(values);
}
}  // namespace nfs::car

#if defined(__i386__)
NFS_BIND_CODE(0x004872e0, nfs::car::SetCollisionInertiaScale);
NFS_DIAGNOSTIC_CODE(0x004872e0, nfs::car::SetCollisionInertiaScale);
NFS_BIND_CODE(0x00487310, nfs::car::SetCollisionMass);
NFS_DIAGNOSTIC_CODE(0x00487310, nfs::car::SetCollisionMass);
NFS_BIND_CODE(0x00487330, nfs::car::SetCollisionLocalCenter);
NFS_DIAGNOSTIC_CODE(0x00487330, nfs::car::SetCollisionLocalCenter);
NFS_BIND_CODE(0x0068a580, nfs::car::SetCollisionWorldOrigin);
NFS_DIAGNOSTIC_CODE(0x0068a580, nfs::car::SetCollisionWorldOrigin);
NFS_BIND_CODE(0x0068a5c0, nfs::car::SetCollisionInertiaDiagonal);
NFS_DIAGNOSTIC_CODE(0x0068a5c0, nfs::car::SetCollisionInertiaDiagonal);

#endif
