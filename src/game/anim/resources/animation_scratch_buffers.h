#pragma once

#include <cstddef>
#include <cstdint>

#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#endif

namespace nfs::anim {

using QuaternionBlendScratch = float[4];
static_assert(sizeof(QuaternionBlendScratch) == 0x10);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern QuaternionBlendScratch quaternionBlendScratch __asm__("quaternionBlendScratch");
#endif

inline QuaternionBlendScratch& AnimationQuaternionBlendScratch() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return quaternionBlendScratch;
#else
    return *reinterpret_cast<QuaternionBlendScratch*>(0x0091133cu);
#endif
}

struct [[gnu::may_alias]] AnimationScratchBuffer {
    void* memory;
    unsigned bytes;
    int users;
};

inline constexpr unsigned kAnimationScratchBufferCount = 3;
using AnimationScratchBufferArray = AnimationScratchBuffer[kAnimationScratchBufferCount];

struct AnimationScratchStorage {
    AnimationScratchBufferArray buffers;
    // This live startup word begins at the one-past address of the array.
    std::uint32_t followingStartupWord;
};

static_assert(alignof(AnimationScratchBuffer) == 4);
static_assert(sizeof(AnimationScratchBuffer) == 0xc);
static_assert(offsetof(AnimationScratchBuffer, memory) == 0);
static_assert(offsetof(AnimationScratchBuffer, bytes) == 4);
static_assert(offsetof(AnimationScratchBuffer, users) == 8);
static_assert(offsetof(AnimationScratchStorage, buffers) == 0);
static_assert(offsetof(AnimationScratchStorage, followingStartupWord) == 0x24);
static_assert(sizeof(AnimationScratchStorage) == 0x28);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern AnimationScratchStorage animationScratchStorage __asm__("animationScratchStorage");
#endif

inline AnimationScratchBufferArray& AnimationScratchBuffers() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return animationScratchStorage.buffers;
#else
    return *reinterpret_cast<AnimationScratchBufferArray*>(NFS_AT(bss_00911800));
#endif
}

}  // namespace nfs::anim
