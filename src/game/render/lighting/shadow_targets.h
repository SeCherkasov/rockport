#pragma once

#include <cstddef>

namespace nfs::render {

struct ShadowTargetSlots {
    void* colourSurface;
    void* colourTexture;
    void* depthSurface;
    void* depthTexture;
};
static_assert(offsetof(ShadowTargetSlots, colourTexture) == 4);
static_assert(offsetof(ShadowTargetSlots, depthSurface) == 8);
static_assert(offsetof(ShadowTargetSlots, depthTexture) == 12);
static_assert(sizeof(ShadowTargetSlots) == 16);

// Owns the active shadow dimensions and replaces the complete target set.
class ShadowTargets final {
public:
    static int Create();
    static void Refresh();
    static unsigned Width();
    static unsigned Height();
    static void ReleaseReferences();
    static void ReleaseAndClearReferences();
    static volatile ShadowTargetSlots& LiveSlots() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return slots_;
#else
        return *reinterpret_cast<volatile ShadowTargetSlots*>(0x00982cecu);
#endif
    }

private:
    struct Resources;
    static ShadowTargetSlots slots_;
    static unsigned activeWidth;
    static unsigned activeHeight;
    static bool Allocate(Resources&, void* device, unsigned width, unsigned height);
    static void Release(Resources&);
    static void Publish(const Resources&);
};
}  // namespace nfs::render
