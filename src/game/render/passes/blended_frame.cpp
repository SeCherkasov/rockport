#include "game/render/passes/blended_frame.h"
#include "game/render/passes/frontend_quad_vertices.h"
#include <bit>
#include "platform/render.h"
#include "platform/render/materials.h"

namespace nfs::render {
void BuildBlendedQuad(unsigned width, unsigned height, BlendedVertex (&quad)[4]) {
    const auto u = SurfaceSampleRange(width), v = SurfaceSampleRange(height);
    for (unsigned i = 0; i < 4; ++i) {
        quad[i] = {i == 1 || i == 2 ? 1.f : -1.f, i < 2 ? 1.f : -1.f,
                   0, 1, i == 1 || i == 2 ? u.last : u.first, i < 2 ? v.first : v.last};
    }
}

void RenderBlendedFrame(volatile int& current, const volatile unsigned char& direct,
                        BlendedFramePass& renderer, BlendedShaderEnvironment& environment,
                        BlendedShaderParameters& parameters) {
    auto next = [](int i) { return std::bit_cast<int>(unsigned(i) + 1u) % 2; };
    unsigned width, height;
    const bool twoPass = environment.services.SecondPass();
    void* target = direct && !twoPass ? renderer.Display() : renderer.Surface(next(current));
    renderer.Begin(target, width, height);
    renderer.BindSource(current);
    renderer.BindReduced();
    renderer.DisableDepthTest();
    PublishBlendedShaderParameters(environment, parameters);
    BlendedVertex quad[4];
    BuildBlendedQuad(width, height, quad);
    renderer.ForgetVertexBuffer();
    renderer.Draw(0, quad);
    const int flipped = next(current);
    current = flipped;
    if (twoPass) {
        renderer.SetTarget(direct ? renderer.Display() : renderer.Surface(next(flipped)));
        renderer.BindSource(current);
        renderer.Draw(1, quad);
        current = next(current);
    }
    renderer.Finish();
}
}

namespace nfs::render {
void* PlatformBlendedFramePass::Surface(int index) { return runtime_.surfaces[index]; }
void* PlatformBlendedFramePass::Display() { return runtime_.display; }
void PlatformBlendedFramePass::SetTarget(void* target) {
    platform::render::SetRenderTarget(runtime_.device,0,target);
}
void PlatformBlendedFramePass::Begin(void* target,unsigned& width,unsigned& height) {
    platform::render::ImageInfo description;
    platform::render::GetSurfaceInfo(target,&description);
    width=description.size.width;
    height=description.size.height;
    SetTarget(target);
    platform::render::SetDepthSurface(runtime_.device,nullptr);
    runtime_.activeShader=&shader_;
    shader_.begin(shader_.context);
    platform::render::SetVertexDeclaration(runtime_.device,shader_.vertexDeclaration);
    unsigned passes;
    platform::render::BeginMaterial(shader_.material,&passes,0);
}
void PlatformBlendedFramePass::BindSource(int index) {
    void* texture=runtime_.textures[index];
    platform::render::MaterialSetTexture(shader_.material,
        static_cast<platform::render::MaterialParameter*>(shader_.sourceHandle),texture);
}
void PlatformBlendedFramePass::BindReduced() {
    void* texture=runtime_.reduced;
    platform::render::MaterialSetTexture(shader_.material,
        static_cast<platform::render::MaterialParameter*>(shader_.reducedHandle),texture);
}
void PlatformBlendedFramePass::DisableDepthTest() {
    platform::render::SetPipelineProperty(runtime_.device,platform::render::gpu::PipelineProperty::DepthTest,0);
}
void PlatformBlendedFramePass::ForgetVertexBuffer() { runtime_.vertexBuffer=nullptr; }
void PlatformBlendedFramePass::Draw(unsigned pass,const BlendedVertex (&quad)[4]) {
    platform::render::CommitMaterial(shader_.material);
    platform::render::BeginMaterialPass(shader_.material,pass);
    platform::render::SubmitVertices(runtime_.device,platform::render::gpu::Primitive::TriangleFan,4,quad,sizeof(BlendedVertex));
    platform::render::EndMaterialPass(shader_.material);
}
void PlatformBlendedFramePass::Finish() {
    shader_.end(shader_.context);
    platform::render::EndMaterial(shader_.material);
    BlendedFrameView* view=runtime_.activeView;
    runtime_.activeShader=nullptr;
    runtime_.flush(runtime_.context);
    SetTarget(view->colourSurface);
    platform::render::SetDepthSurface(runtime_.device,view->depthSurface);
    const platform::render::gpu::Viewport viewport{0,0,view->width,view->height,0,1};
    platform::render::SetViewport(runtime_.device,viewport);
    runtime_.activeShader=nullptr;
    runtime_.activeView=view;
}
} // namespace nfs::render
