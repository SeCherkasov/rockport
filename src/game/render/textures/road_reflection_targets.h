#pragma once
#include "platform/render_gpu.h"

#include <cstddef>

namespace nfs::render {

struct RoadReflectionTargetSlots {
    void* primarySurface;
    void* primaryTexture;
    void* secondarySurface;
    void* secondaryTexture;
    void* depthSurface;
};
static_assert(offsetof(RoadReflectionTargetSlots, primarySurface) == 0x0);
static_assert(offsetof(RoadReflectionTargetSlots, primaryTexture) == 0x4);
static_assert(offsetof(RoadReflectionTargetSlots, secondarySurface) == 0x8);
static_assert(offsetof(RoadReflectionTargetSlots, secondaryTexture) == 0xc);
static_assert(offsetof(RoadReflectionTargetSlots, depthSurface) == 0x10);
static_assert(sizeof(RoadReflectionTargetSlots) == 0x14);

// Builds the road-reflection texture/surfaces and their optional second pair.
class RoadReflectionTargets final {
public:
    // Native result: zero on success; on failure, the final surface's release
    // count, or zero when that surface was absent. This is not an HRESULT.
    static unsigned Create();
    static RoadReflectionTargetSlots& Slots() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return slots_;
#else
        return *reinterpret_cast<RoadReflectionTargetSlots*>(0x00982A68u);
#endif
    }
    static volatile RoadReflectionTargetSlots& LiveSlots() { return Slots(); }

private:
    static RoadReflectionTargetSlots slots_;
    struct Extent;
    static long CreatePrimaryTexture(void* device, const Extent& extent,
                                     platform::render::gpu::Format format, bool enabled);
    static void InitializeFallbackTexel();
    static bool CreatePrimarySurfaces(const Extent& extent);
    static bool CreateSecondaryTargets(const Extent& extent);
    static unsigned DisableAndRelease();
};

}  // namespace nfs::render
