#if defined(__x86_64__)
#include "game/render/passes/postprocess_material_sink.h"
#include "platform/render.h"
#include <cstdlib>

namespace nfs::render {
namespace gpu = platform::render::gpu;
namespace render = platform::render;
namespace {
unsigned BlendFactor(unsigned value) {
    if (value == 14) return unsigned(gpu::BlendFactor::Constant);
    if (value == 15) return unsigned(gpu::BlendFactor::InverseConstant);
    return value >= 1 && value <= 11 ? value - 1 : unsigned(gpu::BlendFactor::Zero);
}
render::MaterialParameter* Parameter(PostprocessShader& shader, PostprocessParameter p) {
    switch (p) {
    case PostprocessParameter::Weights: return shader.weights;
    case PostprocessParameter::TapVector: return shader.tapVector;
    case PostprocessParameter::TapLevel: return shader.tapLevel;
    case PostprocessParameter::GradeVector: return shader.gradeVector;
    case PostprocessParameter::GradeLevel: return shader.gradeLevel;
    case PostprocessParameter::GradeFixed: return shader.gradeFixed;
    }
    std::abort();
}
}
PostprocessExtent PostprocessMaterialSink::SurfaceSize(void* surface) {
    render::ImageInfo info;
    render::GetSurfaceInfo(surface, &info);
    return {info.size.width, info.size.height};
}
PostprocessExtent PostprocessMaterialSink::TextureSize(void* texture) {
    render::ImageInfo info;
    render::GetTextureInfo(texture, 0, &info);
    return {info.size.width, info.size.height};
}
void PostprocessMaterialSink::Begin(const PostprocessPassSetup& setup) {
    setup_ = setup;
    if (setup.target) render::SetRenderTarget(state_.device, 0, setup.target);
    if (setup.clearDepth) render::SetDepthSurface(state_.device, nullptr);
    shader_ = state_.shaders[setup.shader];
    if (!shader_ || !shader_->prepare || !shader_->finish || !state_.flush) std::abort();
    shader_->prepare(*shader_);
    render::SetVertexDeclaration(state_.device, shader_->declaration);
    unsigned passes;
    render::BeginMaterial(shader_->material, &passes, 0);
}
void PostprocessMaterialSink::SampleCount(unsigned shader, unsigned count) {
    auto* owner = state_.shaders[shader];
    if (!owner) std::abort();
    render::MaterialSetInt(owner->material, owner->samples, count);
}
void PostprocessMaterialSink::Texture(unsigned slot, void* texture) {
    render::MaterialSetTexture(shader_->material, shader_->textures[slot], texture);
}
void PostprocessMaterialSink::Vectors(PostprocessParameter p, const float* values, unsigned count) {
    auto* parameter = Parameter(*shader_, p);
    if (count == 1) render::MaterialSetVector(shader_->material, parameter, values);
    else render::MaterialSetVectorArray(shader_->material, parameter, values, count);
}
void PostprocessMaterialSink::Scalar(PostprocessParameter p, unsigned value) {
    render::MaterialSetFloatWords(shader_->material, Parameter(*shader_, p), value);
}
void PostprocessMaterialSink::Identity() {
    static constexpr float identity[16] = {1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1};
    render::SetSceneMatrix(state_.device, render::SceneMatrix::World, 0, identity);
    render::SetSceneMatrix(state_.device, render::SceneMatrix::View, 0, identity);
    render::SetSceneMatrix(state_.device, render::SceneMatrix::Projection, 0, identity);
}
void PostprocessMaterialSink::Submit(const void* vertices, unsigned count, unsigned stride) {
    if (setup_.resetAlphaTest) {
        state_.alphaTest = state_.alphaReference = 0;
    }
    const unsigned alpha[] = {state_.alphaTest, state_.alphaReference, setup_.blend,
                              BlendFactor(setup_.source), BlendFactor(setup_.destination)};
    render::MaterialSetIntArray(shader_->material, shader_->alphaStates, alpha, 5);
    render::BeginMaterialPass(shader_->material, setup_.pass);
    render::CommitMaterial(shader_->material);
    render::SetSurfaceVertexLayout(state_.device, setup_.fourUv
        ? render::SurfaceVertexLayout::PositionColourFourUv2 : render::SurfaceVertexLayout::PositionColourUv2);
    render::SubmitVertices(state_.device, gpu::Primitive::TriangleFan, count, vertices, stride);
}
long PostprocessMaterialSink::End() {
    render::EndMaterialPass(shader_->material);
    shader_->finish(*shader_);
    render::EndMaterial(shader_->material);
    state_.flush(state_.queue);
    render::SetRenderTarget(state_.device, 0, state_.restoredTarget);
    render::SetDepthSurface(state_.device, state_.restoredDepth);
    return render::SetViewport(state_.device, state_.restoredViewport);
}
} // namespace nfs::render
#endif
