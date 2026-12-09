#include "game/car/physics/collision_frame_builder.h"
#if defined(__i386__)
#include "core/hook.h"
#endif

namespace nfs::car {
void* NFS_THISCALL BuildCollisionFrameValues(void* self, const void* basis,
    float mass, const float* inertiaScale, const float* localCenter,
    const float* linearVelocity, const float* angularVelocity, const float* worldOrigin) {
    return &CollisionFrameBuilder(*static_cast<CollisionFrame*>(self))
        .FromValueArguments(basis, mass, inertiaScale, localCenter,
                            linearVelocity, angularVelocity, worldOrigin);
}
void* NFS_THISCALL BuildCollisionFrameSource(void* self, void* source) {
    return &CollisionFrameBuilder(*static_cast<CollisionFrame*>(self)).FromSource(source);
}
}
#if defined(__i386__)
NFS_BIND_CODE(0x00487000, nfs::car::BuildCollisionFrameValues);
NFS_DIAGNOSTIC_CODE(0x00487000, nfs::car::BuildCollisionFrameValues);
NFS_BIND_CODE(0x00487160, nfs::car::BuildCollisionFrameSource);
NFS_DIAGNOSTIC_CODE(0x00487160, nfs::car::BuildCollisionFrameSource);

#endif
