#pragma once

#include "game/containers/policy_array.h"

namespace nfs::world {

// The fixed array policy uses the buffer immediately after the array header.
struct ColliderRegistry {
    static constexpr unsigned kEmbeddedCapacity = 100;

    array::Array descriptor;
    unsigned embedded[kEmbeddedCapacity];
};
static_assert(offsetof(ColliderRegistry, descriptor) == 0);
static_assert(offsetof(ColliderRegistry, embedded) == 0x10);
static_assert(sizeof(ColliderRegistry) == 0x1a0);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
namespace detail {
alignas(16) extern ColliderRegistry colliderRegistry;
}  // namespace detail
#endif

inline ColliderRegistry& WorldColliderRegistry() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return detail::colliderRegistry;
#else
    return *reinterpret_cast<ColliderRegistry*>(0x009b3c80u);
#endif
}

}  // namespace nfs::world
