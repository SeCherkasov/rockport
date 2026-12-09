#pragma once
#include "game/world/weather/rain_render.h"
#include "platform/render/materials.h"
#include "platform/render/pipeline_state.h"
namespace nfs::world {
// Native owner storage for the existing indexed quad buffer; no PE pointers
// or borrowed device addresses are narrowed into its scalar counters.
struct RainGpuBuffer {
    void* volatile vertices;
    void* volatile indices;
    unsigned volatile vertexCapacity,discardCursor,vertexCount,startVertex,vertexStride;
    unsigned char volatile applyBlend,locked,mark25,mark34;
    RainVertex* data;
    RainVertex* end;
    RainVertex* current;
};
class RainGpuOwner {
public:
    virtual float* AllocateMatrix()=0;
    virtual void BindTexture(void*)=0;
    // The shader owner retains the cached alpha state, as in 6C6810.
    virtual void Blend(bool,platform::render::gpu::BlendFactor,platform::render::gpu::BlendFactor)=0;
    virtual ~RainGpuOwner()=default;
};
struct RainGpuRuntime {
    void* const volatile& device;
    platform::render::Material* const volatile& material;
    RainGpuBuffer& buffer;
    render::FrameMatrixEnvironment& matrices;
    RainGpuOwner& owner;
};
class PlatformRainBatchServices final:public RainBatchServices {
    RainGpuRuntime& runtime;
public:
    explicit PlatformRainBatchServices(RainGpuRuntime& runtime):runtime(runtime){}
    float* AllocateMatrix() override;
    std::span<RainVertex> Begin(unsigned view,void* texture,const float* matrix,unsigned quads) override;
    void End(unsigned writtenVertices) override;
};
}
