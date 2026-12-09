#pragma once

#include "platform/render_gpu.h"

namespace nfs::render {

// Runtime target choices are native formats; texture-pack tags are decoded by
// the asset loader and never used to describe an allocation here.
struct RenderTargetFormats {
    platform::render::gpu::Format presentation = platform::render::gpu::Format::BGRA8;
    platform::render::gpu::Format environment = platform::render::gpu::Format::BGRA8;
    platform::render::gpu::Format environmentDepth = platform::render::gpu::Format::Depth16;
    platform::render::gpu::Format scene = platform::render::gpu::Format::BGRA8;
    platform::render::gpu::Format sceneDepth = platform::render::gpu::Format::Depth16;
    platform::render::gpu::Format sceneFilter = platform::render::gpu::Format::BGRA8;
    platform::render::gpu::Format postprocess = platform::render::gpu::Format::BGRA8;
    platform::render::gpu::Format colourRamp = platform::render::gpu::Format::BGRA8;
    platform::render::gpu::Format visualLookup = platform::render::gpu::Format::BGRA8;
    platform::render::gpu::Format contrastLookup = platform::render::gpu::Format::BGRA8;
};
inline RenderTargetFormats& TargetFormats() {
    static constinit RenderTargetFormats formats;
    return formats;
}

}  // namespace nfs::render
