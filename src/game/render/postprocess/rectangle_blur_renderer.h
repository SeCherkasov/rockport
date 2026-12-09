#pragma once

namespace nfs::render {

class RectangleBlurRenderer final {
public:
    static void Render(void* view, unsigned char direct);

private:
    struct RenderArguments;
    struct Workspace;
    friend struct RectangleBlurRendererEntry;

    static void RenderBorrowed(RenderArguments& arguments);
    static void* CopyScene(unsigned char direct, Workspace& work);
    static void* Begin(void* subject, Workspace& work);
    static void ResetMatrices(void* firstView, RenderArguments& arguments,
                              Workspace& work);
    static void BuildQuad(Workspace& work);
    static void Draw(void* effect, Workspace& work);
};

}  // namespace nfs::render

#if defined(__x86_64__)
#include "game/render/passes/native_postprocess_pass.h"
#include "game/render/postprocess/surface_quad_pass.h"
#include "game/render/scene/frame_matrix_publication.h"
#include "game/render/scene/scene_view.h"
namespace nfs::render {
struct RectangleBlurSubject { unsigned unknown00; float center[2]; };
struct RectangleBlurShader : FrameShaderBinding {
    void* owner;
    void (*begin)(void*);
    void (*end)(void*);
    void* volatile declaration;
    platform::render::MaterialParameter *texture, *alpha;
};
struct RectangleBlurArguments { SceneView* volatile view; volatile unsigned char direct; };
struct RectangleBlurFrame {
    PostprocessPassState& copy;
    PostprocessPassSink& sink;
    volatile int& surfaceIndex;
    void* const volatile* surfaces;
    void* const volatile* textures;
    void* const volatile& displaySurface;
    void* const volatile& reducedSurface;
    void* const volatile& reducedTexture;
    void* const volatile& device;
    const volatile unsigned char& enabled;
    const volatile float& width;
    const volatile float& height;
    const volatile float& scaleU;
    const volatile float& scaleV;
    RectangleBlurShader* const volatile& shader;
    FrameShaderBinding* volatile& active;
    unsigned (&alphaWords)[5];
    FrameMatrixEnvironment& matrices;
    FrontendQuadEnvironment& quads;
};
// Resource and stencil ownership stays with the supplied frontend backend.
// The material passes and final vertex submission use the live renderer state.
class PlatformRectangleBlurQuadGpu final : public FrontendQuadGpu {
public:
    PlatformRectangleBlurQuadGpu(FrontendQuadGpu& resources,
        FrameShaderBinding* const volatile& shader, void* const volatile& device,
        void* volatile& vertexBuffer, unsigned& counter)
        : resources_(resources), shader_(shader), device_(device),
          vertexBuffer_(vertexBuffer), counter_(counter) {}
    void BindTexture(void*) override;
    void BindPendingTexture(void*) override;
    void ConfigureLayout(bool) override;
    void ForgetVertexBuffer() override;
    void ConfigureStencil(bool, unsigned char) override;
    void CommitMaterial() override;
    void BeginPass() override;
    void SubmitTriangleFan(const FrontendQuadVertex (&)[4]) override;
    void EndPass() override;
    void DisableStencil() override;
    void IncrementCounter() override;
    void RestoreTextureProjection() override;
private:
    FrontendQuadGpu& resources_;
    FrameShaderBinding* const volatile& shader_;
    void* const volatile& device_;
    void* volatile& vertexBuffer_;
    unsigned& counter_;
};
void RenderRectangleBlur(RectangleBlurFrame&, RectangleBlurArguments&);
}

#endif
