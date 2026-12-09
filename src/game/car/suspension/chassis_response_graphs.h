#pragma once

#include <cstddef>

namespace nfs::car {

// The keyed sampler takes a flat run of binary32 key/value pairs.
struct ChassisResponseGraph {
    const float* points;
    int count;
};
static_assert(offsetof(ChassisResponseGraph, count) == sizeof(void*));
#if defined(__i386__)
static_assert(sizeof(ChassisResponseGraph) == 8);
#endif

class ChassisResponseGraphs final {
public:
    static void InitializeCollisionSteeringFade();
    static void InitializeJumpStabilizerGain();

    [[gnu::always_inline]] static inline ChassisResponseGraph* CollisionSteeringFade() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return &collisionSteeringFade_;
#else
        return reinterpret_cast<ChassisResponseGraph*>(0x00937888u);
#endif
    }

    [[gnu::always_inline]] static inline ChassisResponseGraph* JumpStabilizerGain() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return &jumpStabilizerGain_;
#else
        return reinterpret_cast<ChassisResponseGraph*>(0x009378b4u);
#endif
    }

private:
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    static ChassisResponseGraph collisionSteeringFade_;
    static ChassisResponseGraph jumpStabilizerGain_;
#endif
};

}  // namespace nfs::car
