#pragma once

#include <cstddef>

namespace nfs::render {

// The transition update publishes the scales used by frame and effect passes.
// Scene and shadow passes publish the current mode for screen tint.
struct RenderPassPublication {
    float blendScale;
    float effectLevel;
    unsigned tintMode;
};

static_assert(offsetof(RenderPassPublication, blendScale) == 0);
static_assert(offsetof(RenderPassPublication, effectLevel) == 4);
static_assert(offsetof(RenderPassPublication, tintMode) == 8);
static_assert(sizeof(RenderPassPublication) == 12);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern RenderPassPublication renderPassPublication __asm__("renderPassPublication");
#endif

inline RenderPassPublication& PublishedRenderPass() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return renderPassPublication;
#else
    return *reinterpret_cast<RenderPassPublication*>(0x008fae64u);
#endif
}

inline volatile RenderPassPublication& LiveRenderPass() {
    return PublishedRenderPass();
}

}  // namespace nfs::render
