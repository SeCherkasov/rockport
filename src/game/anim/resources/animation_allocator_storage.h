#pragma once

#include <cstddef>

namespace nfs::anim {

struct AnimationPoolBaseStorage {
    void* base;
    unsigned char reserved[8];
};

struct AnimationChannelManagerStorage {
    void* owner;
    void* current;
};

static_assert(sizeof(unsigned) == 4);
static_assert(sizeof(void*) == 4);
static_assert(sizeof(AnimationPoolBaseStorage) == 0xc);
static_assert(offsetof(AnimationPoolBaseStorage, base) == 0);
static_assert(offsetof(AnimationPoolBaseStorage, reserved) == 4);
static_assert(sizeof(AnimationChannelManagerStorage) == 8);
static_assert(offsetof(AnimationChannelManagerStorage, owner) == 0);
static_assert(offsetof(AnimationChannelManagerStorage, current) == 4);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern unsigned animationPoolCursor __asm__("animationPoolCursor");
extern AnimationPoolBaseStorage animationPoolStorage __asm__("animationPoolStorage");
extern AnimationChannelManagerStorage animationChannelManagers
    __asm__("animationChannelManagers");
#endif

inline unsigned& AnimationPoolCursor() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return animationPoolCursor;
#else
    return *reinterpret_cast<unsigned*>(0x00911760u);
#endif
}

inline void*& AnimationPoolBase() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return animationPoolStorage.base;
#else
    return *reinterpret_cast<void**>(0x009117d0u);
#endif
}

inline AnimationChannelManagerStorage& AnimationChannelManagers() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return animationChannelManagers;
#else
    return *reinterpret_cast<AnimationChannelManagerStorage*>(0x009117f0u);
#endif
}

inline void*& CurrentAnimationChannelManager() {
    return AnimationChannelManagers().current;
}

inline void*& OwnedAnimationChannelManager() {
    return AnimationChannelManagers().owner;
}

inline void* ReadCurrentAnimationChannelManagerVolatile() {
    return static_cast<void* volatile&>(CurrentAnimationChannelManager());
}

inline void* ReadOwnedAnimationChannelManagerVolatile() {
    return static_cast<void* volatile&>(OwnedAnimationChannelManager());
}

inline void PublishAnimationChannelManager(void* manager) {
    // The constructor publishes the working slot before its owning slot.
    static_cast<void* volatile&>(CurrentAnimationChannelManager()) = manager;
    static_cast<void* volatile&>(OwnedAnimationChannelManager()) = manager;
}

}  // namespace nfs::anim
