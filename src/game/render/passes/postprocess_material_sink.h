#pragma once
#include "game/render/passes/native_postprocess_pass.h"
#include "platform/render/materials.h"
#include "platform/render_gpu.h"

namespace nfs::render {
struct PostprocessShader {
    platform::render::Material* material;
    void* declaration;
    platform::render::MaterialParameter* textures[128];
    platform::render::MaterialParameter* weights;
    platform::render::MaterialParameter* samples;
    platform::render::MaterialParameter* alphaStates;
    platform::render::MaterialParameter* tapVector;
    platform::render::MaterialParameter* tapLevel;
    platform::render::MaterialParameter* gradeVector;
    platform::render::MaterialParameter* gradeLevel;
    platform::render::MaterialParameter* gradeFixed;
    void (*prepare)(PostprocessShader&);
    void (*finish)(PostprocessShader&);
};
struct PostprocessMaterialState {
    void* device;
    PostprocessShader* shaders[31];
    void* restoredTarget;
    void* restoredDepth;
    platform::render::gpu::Viewport restoredViewport;
    void* queue;
    void (*flush)(void* queue);
    unsigned alphaTest, alphaReference;
};
// Borrows the device, shader handles, and restoration view from their runtime
// owners. Storage and shader lifecycle installation belong to those owners.
class PostprocessMaterialSink final : public PostprocessPassSink {
public:
    explicit PostprocessMaterialSink(PostprocessMaterialState& state) : state_(state) {}
    PostprocessExtent SurfaceSize(void*) override;
    PostprocessExtent TextureSize(void*) override;
    void Begin(const PostprocessPassSetup&) override;
    void SampleCount(unsigned, unsigned) override;
    void Texture(unsigned, void*) override;
    void Vectors(PostprocessParameter, const float*, unsigned) override;
    void Scalar(PostprocessParameter, unsigned) override;
    void Identity() override;
    void Submit(const void*, unsigned, unsigned) override;
    long End() override;
private:
    PostprocessMaterialState& state_;
    PostprocessPassSetup setup_{};
    PostprocessShader* shader_ = nullptr;
};
} // namespace nfs::render
