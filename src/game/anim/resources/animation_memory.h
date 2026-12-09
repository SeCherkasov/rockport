#pragma once

namespace nfs::anim {
class AnimationMemory {
public:
    using Allocate = void*(unsigned size, unsigned flags);
    using Release = void(void* memory);

    static Allocate* SetAllocator(Allocate* callback);
    static Release* SetRelease(Release* callback);
    static void InitializeEngine();

    // The physical allocator writes the caller's flags cell before forwarding.
    static void* AllocateForEngine(unsigned size, unsigned flags);
    static void ReleaseForEngine(void* memory);
};
}  // namespace nfs::anim
