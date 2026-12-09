#pragma once

#include <cstddef>

namespace nfs::render {

// Known prefix written by 6C8CD0 and read by 6C9680; no allocation size implied.
struct __attribute__((may_alias)) Frustum {
private:
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    static Frustum sharedWorld_;
#endif

    static constexpr auto SharedWorldAddress() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return &sharedWorld_;
#else
        return 0x00987ce0u;
#endif
    }

public:
    using Plane = float[4];

    static Frustum& SharedWorld() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return *SharedWorldAddress();
#else
        return *reinterpret_cast<Frustum*>(SharedWorldAddress());
#endif
    }

    Frustum* Build(const void* matrix);
    // This classifier returns outside=0, inside=1, intersecting=2.
    int ClassifyBox(const void* box) const;
    // Native full physical reply; visibility consumers inspect its low byte.
    static unsigned SweepSharedBox(const float* origin, const float* reach)
        __attribute__((naked));

    Plane planes[6];
    unsigned signMasks[6];
    float corners[8][3];

private:
    struct SharedSweepFrame;
    struct SharedSweepArguments;
    static unsigned RunSharedSweep(SharedSweepFrame*, SharedSweepArguments*);
    static unsigned SweepSphere(SharedSweepFrame*, unsigned seed);
};

static_assert(offsetof(Frustum, planes) == 0);
static_assert(offsetof(Frustum, signMasks) == 0x60);
static_assert(offsetof(Frustum, corners) == 0x78);
static_assert(sizeof(Frustum) == 0xd8);

}  // namespace nfs::render
