#include "game/render/postprocess/rain_overlay.h"
#include "game/render/postprocess/surface_filter_kernels.h"
#include "platform/render.h"
#include <bit>

namespace nfs::render {
namespace {
namespace backend = platform::render;
class Overlay final : public RainDropPass {
public:
    explicit Overlay(RainOverlayFrame& frame) : frame_(frame) {}
    int Count() const override { return frame_.drops->count; }
    const RainDropRecord& Record(int index) const override { return frame_.drops->drops[index]; }
    void SetFade(float fade) override {
        backend::MaterialSetFloat(frame_.shader.material, frame_.shader.fade, fade);
    }
    void SetLocalCenter(float (&center)[4]) override {
        backend::MaterialSetVector(frame_.shader.material, frame_.shader.center, center);
    }
    float Aspect() const override { return frame_.aspect; }
    void Draw(const RainVertex (&quad)[4]) override {
        backend::CommitMaterial(frame_.active->material);
        backend::BeginMaterialPass(frame_.shader.material, 0);
        backend::SubmitVertices(frame_.device, backend::gpu::Primitive::TriangleStrip, 4, quad, sizeof(RainVertex));
        backend::EndMaterialPass(frame_.shader.material);
    }
private:
    RainOverlayFrame& frame_;
};
}

void DrawRainOverlay(RainOverlayFrame& frame, bool direct) {
    if (frame.drops->count == 0)
        return;
    const int index = frame.surfaceIndex;
    void* target;
    if (direct) {
        target = frame.displaySurface;
    } else {
        const int next = std::bit_cast<int>(unsigned(index) + 1) % 2;
        target = frame.surfaces[next];
        frame.surfaceIndex = next;
    }
    void* source = frame.textures[index];
    RenderTapPass(frame.copy, frame.sink, target, source, 1, &SurfaceFilterKernels::Copy(), 0);
    backend::SetRenderTarget(frame.device, 0, target);
    backend::SetDepthSurface(frame.device, nullptr);
    auto& shader = frame.shader;
    frame.active = &shader;
    shader.begin(shader.owner);
    backend::SetVertexDeclaration(frame.device, shader.declaration);
    unsigned passes;
    backend::BeginMaterial(shader.material, &passes, 0);
    backend::MaterialSetTexture(shader.material, shader.source, source);
    void* texture = frame.dropletTexture(frame.owner);
    backend::MaterialSetTexture(shader.material, shader.droplet, texture);
    Overlay overlay(frame);
    RenderRainDrops(overlay);
    backend::SetPipelineProperty(frame.device, backend::gpu::PipelineProperty::DepthWrite, 1);
    backend::SetPipelineProperty(frame.device, backend::gpu::PipelineProperty::DepthTest, 1);
    shader.end(shader.owner);
    backend::EndMaterial(shader.material);
    frame.active = nullptr;
}
}
