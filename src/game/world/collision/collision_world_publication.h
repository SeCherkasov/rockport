#pragma once

#include <cstddef>

namespace nfs::world {

struct CollisionWorldPublication {
    void* root;
    unsigned snapshotBytes;
    void* liveImage;
    const void* savedImage;
    unsigned char* instancePackTable;
    unsigned short visitStamp;
};
static_assert(offsetof(CollisionWorldPublication, root) == 0x00);
static_assert(offsetof(CollisionWorldPublication, snapshotBytes) == 0x04);
static_assert(offsetof(CollisionWorldPublication, liveImage) == 0x08);
static_assert(offsetof(CollisionWorldPublication, savedImage) == 0x0c);
static_assert(offsetof(CollisionWorldPublication, instancePackTable) == 0x10);
static_assert(offsetof(CollisionWorldPublication, visitStamp) == 0x14);
static_assert(sizeof(CollisionWorldPublication) == 0x18);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
namespace detail {
extern CollisionWorldPublication collisionWorldPublication
    __asm__("nfs_world_collision_publication");
}  // namespace detail
#endif

inline __attribute__((always_inline)) CollisionWorldPublication& CollisionWorld() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return detail::collisionWorldPublication;
#else
    return *reinterpret_cast<CollisionWorldPublication*>(0x009b3890u);
#endif
}

// A few entry points must observe the load even if they do not use its value.
inline __attribute__((always_inline)) volatile CollisionWorldPublication& VolatileCollisionWorld() {
    return CollisionWorld();
}

}  // namespace nfs::world
