#pragma once

#include "core/original_data/copy.h"

namespace nfs::anim {

// The animation library publishes these callbacks for resource clients.
// Its relays forward the caller's stack, so callers supply the signature
// they actually use (the allocation tag is a pointer or a raw word).
struct AnimationReleaseSlot {
    NfsCodePtr callback;
    unsigned reserved;
};
static_assert(sizeof(AnimationReleaseSlot) == 8);
static_assert(offsetof(AnimationReleaseSlot, reserved) == 4);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern NfsCodePtr animationAllocationSlot __asm__("animationAllocationSlot");
extern AnimationReleaseSlot animationReleaseSlot __asm__("animationReleaseSlot");
#endif

inline NfsCodePtr& AnimationAllocationSlot() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return animationAllocationSlot;
#else
    return *reinterpret_cast<NfsCodePtr*>(0x008ee4d0u);
#endif
}

inline NfsCodePtr& AnimationReleaseCallback() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return animationReleaseSlot.callback;
#else
    return reinterpret_cast<AnimationReleaseSlot*>(0x008ee4d4u)->callback;
#endif
}

template<class Function, bool ReadVolatile = false>
inline Function* ReadAnimationAllocator() {
    if constexpr (ReadVolatile) {
        return reinterpret_cast<Function*>(
            static_cast<NfsCodePtr volatile&>(AnimationAllocationSlot()));
    } else {
        return reinterpret_cast<Function*>(AnimationAllocationSlot());
    }
}

template<class Function, bool ReadVolatile = false>
inline Function* ReadAnimationReleaser() {
    if constexpr (ReadVolatile) {
        return reinterpret_cast<Function*>(
            static_cast<NfsCodePtr volatile&>(AnimationReleaseCallback()));
    } else {
        return reinterpret_cast<Function*>(AnimationReleaseCallback());
    }
}

}  // namespace nfs::anim
