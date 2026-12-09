#if defined(__x86_64__)
#include "game/render/postprocess/rectangle_blur_renderer.h"
#include "game/render/postprocess/surface_filter_kernels.h"
#include "platform/render/math.h"
#include "platform/render/materials.h"
#include "platform/render.h"
#include <bit>
#include <cstring>

namespace nfs::render {
void PlatformRectangleBlurQuadGpu::BindTexture(void* texture) { resources_.BindTexture(texture); }
void PlatformRectangleBlurQuadGpu::BindPendingTexture(void* texture) { resources_.BindPendingTexture(texture); }
void PlatformRectangleBlurQuadGpu::ConfigureLayout(bool xbox) { resources_.ConfigureLayout(xbox); }
void PlatformRectangleBlurQuadGpu::ForgetVertexBuffer() { vertexBuffer_ = nullptr; }
void PlatformRectangleBlurQuadGpu::ConfigureStencil(bool hashed, unsigned char kind) {
    resources_.ConfigureStencil(hashed, kind);
}
void PlatformRectangleBlurQuadGpu::CommitMaterial() { platform::render::CommitMaterial(shader_->material); }
void PlatformRectangleBlurQuadGpu::BeginPass() { platform::render::BeginMaterialPass(shader_->material, 0); }
void PlatformRectangleBlurQuadGpu::SubmitTriangleFan(const FrontendQuadVertex (&vertices)[4]) {
    platform::render::SubmitVertices(device_, platform::render::gpu::Primitive::TriangleFan,
                                     4, vertices, sizeof(FrontendQuadVertex));
}
void PlatformRectangleBlurQuadGpu::EndPass() { platform::render::EndMaterialPass(shader_->material); }
void PlatformRectangleBlurQuadGpu::DisableStencil() { resources_.DisableStencil(); }
void PlatformRectangleBlurQuadGpu::IncrementCounter() { ++counter_; }
void PlatformRectangleBlurQuadGpu::RestoreTextureProjection() { resources_.RestoreTextureProjection(); }

namespace {
int NextRectangleSurface(int index) {
    return std::bit_cast<int>(unsigned(index) + 1u) % 2;
}
void CopyRectangleSurface(RectangleBlurFrame& frame, void* target) {
    void* const source = frame.textures[frame.surfaceIndex];
    RenderTapPass(frame.copy, frame.sink, target, source, 1, &SurfaceFilterKernels::Copy(), 0);
}
} // namespace

void RenderRectangleBlur(RectangleBlurFrame& frame, RectangleBlurArguments& arguments) {
    SceneView* const firstView = arguments.view;
    const auto* subject = static_cast<const RectangleBlurSubject*>(firstView->unknown6c);
    if (!subject || !frame.enabled) return;
    void* target;
    void* texture;
    if (!arguments.direct) {
        const int next = NextRectangleSurface(frame.surfaceIndex);
        target = frame.surfaces[next];
        texture = frame.reducedTexture;
    } else {
        texture = frame.reducedTexture;
        target = frame.displaySurface;
    }
    CopyRectangleSurface(frame, frame.reducedSurface);
    CopyRectangleSurface(frame, target);
    frame.surfaceIndex = NextRectangleSurface(frame.surfaceIndex);
    platform::render::SetRenderTarget(frame.device, 0, target);

    ScreenRectangle rectangle;
    std::memcpy(&rectangle, subject->center, 8);
    rectangle.width = frame.width;
    rectangle.height = frame.height;
    RectangleBlurShader* const effect = frame.shader;
    frame.active = effect;
    CenterBlurRectangle(rectangle);
    effect->begin(effect->owner);
    platform::render::SetVertexDeclaration(frame.device, effect->declaration);
    unsigned passes;
    platform::render::BeginMaterial(effect->material, &passes, 0);

    float identity[16]{};
    for (unsigned i = 0; i < 4; ++i) identity[i * 5] = 1;
    auto* matrices = static_cast<float*>(firstView->platform);
    std::memcpy(matrices, identity, 64);
    platform::render::MatrixMultiply(matrices + 32, matrices, matrices + 16);
    // Re-read the borrowed view after the first multiply, as the retail caller does.
    matrices = static_cast<float*>(arguments.view->platform);
    std::memcpy(matrices + 16, identity, 64);
    platform::render::MatrixMultiply(matrices + 32, matrices, matrices + 16);
    FrameMatrixArguments publication{identity, 0};
    PublishFrameMatrices(frame.matrices, publication);

    FrontendQuadShape quad{};
    SetBlurSurfaceQuad(rectangle, frame.scaleU, frame.scaleV, quad);
    platform::render::SetPipelineProperty(frame.device, platform::render::gpu::PipelineProperty::DepthWrite, 0);
    platform::render::SetPipelineProperty(frame.device, platform::render::gpu::PipelineProperty::DepthTest, 0);
    RectangleBlurShader* const current = frame.shader;
    platform::render::MaterialSetTexture(current->material, current->texture, texture);
    frame.alphaWords[0] = 0;
    frame.alphaWords[1] = 1;
    frame.alphaWords[2] = 0;
    frame.alphaWords[3] = 5;
    frame.alphaWords[4] = 6;
    // AlphaState::Commit reads the active shader, which can differ from slot 9.
    auto* const active = static_cast<RectangleBlurShader*>(frame.active);
    platform::render::MaterialSetIntArray(active->material, active->alpha, frame.alphaWords, 5);
    FrontendQuadArguments draw{&quad, nullptr, 0};
    PublishFrontendQuad(frame.quads, draw);
    effect->end(effect->owner);
    platform::render::EndMaterial(effect->material);
    frame.active = nullptr;
    platform::render::SetPipelineProperty(frame.device, platform::render::gpu::PipelineProperty::DepthWrite, 1);
    platform::render::SetPipelineProperty(frame.device, platform::render::gpu::PipelineProperty::DepthTest, 1);
}
} // namespace nfs::render
#else
#include "game/render/shaders/xbox360_parameters.h"
#include "platform/render/materials.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/message/original_data/nis_pixelation_gate.h"
#include "game/render/scene/frame_matrices.h"
#include "game/render/textures/postprocess_targets.h"
#include "game/render/shaders/shader_texture_state.h"
#include "game/render/shaders/shader_registry.h"
#include "game/render/shaders/alpha_state.h"
#include "game/render/passes/frontend_quad_renderer.h"
#include "game/render/postprocess/rectangle_blur_renderer.h"
#include "game/render/postprocess/screen_effect_geometry.h"
#include "game/render/passes/fullscreen_pass_renderer.h"
#include "game/render/postprocess/surface_filter_kernels.h"
#include "game/frontend/widescreen.h"
#include "platform/render.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::render {
void* NFS_THISCALL Reset_6c0a30(void* self);
void* NFS_STDCALL MatrixMultiply_7e7d5e(void* out, const void* first, const void* second);

struct __attribute__((may_alias)) RectangleBlurRenderer::RenderArguments {
    void* volatile view;
    volatile unsigned char direct;
    unsigned char padding[3];
};

struct RectangleBlurRenderer::Workspace {
    unsigned char unknown00[0x18];
    float x;
    float y;
    union { unsigned passes; float right; } sample;
    float width;
    void* texture;
    float height;
    unsigned identity[16];
    unsigned char quad[0x94];
};

namespace {

template <class T>
volatile T& At(void* base, unsigned offset = 0) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
volatile T& Global(unsigned address) {
    return At<T>(reinterpret_cast<void*>(address));
}

using EffectCallback = void NFS_THISCALL(void* self);
void EffectCall(void* effect, unsigned slot) {
    auto* callback = At<EffectCallback*>(At<void*>(effect), slot);
    callback(effect);
}

void* Device() { return Global<void*>(NFS_AT(bss_00982BDC)); }

void SetState(::nfs::platform::render::gpu::PipelineProperty state, unsigned value) {
    ::nfs::platform::render::SetPipelineProperty(Device(), state, value);
}

int NextSurface(int index) {
    return static_cast<int>(static_cast<unsigned>(index) + 1u) % 2;
}

void CopyPass(void* target) {
    const int index = Global<int>(NFS_AT(bss_00982C60));
    void* const source = Global<void*>(shader_texture_state::TextureAddress() + static_cast<unsigned>(index) * 4u);
    FullscreenPassRenderer::RenderTaps(target, source, 1, &SurfaceFilterKernels::Copy(), 0);
}

}  // namespace

void RectangleBlurRenderer::Render(void* view, unsigned char direct) {
    RenderArguments arguments{view, direct, {}};
    RenderBorrowed(arguments);
}

void RectangleBlurRenderer::RenderBorrowed(RenderArguments& arguments) {
    static_assert(sizeof(RenderArguments) == 8);
    static_assert(__builtin_offsetof(Workspace, x) == 0x18);
    static_assert(__builtin_offsetof(Workspace, sample) == 0x20);
    static_assert(__builtin_offsetof(Workspace, texture) == 0x28);
    static_assert(__builtin_offsetof(Workspace, identity) == 0x30);
    static_assert(__builtin_offsetof(Workspace, quad) == 0x70);
    void* const view = arguments.view;
    void* const subject = At<void*>(view, 0x6c);
    if (!subject || !Global<unsigned char>(NFS_AT(nisPixelationEnableStorage))) return;
    alignas(16) Workspace work;
    void* const target = CopyScene(arguments.direct, work);
    ::nfs::platform::render::SetRenderTarget(Device(), 0, target);
    void* const effect = Begin(subject, work);
    ResetMatrices(view, arguments, work);
    BuildQuad(work);
    Draw(effect, work);
}

void* RectangleBlurRenderer::CopyScene(unsigned char direct, Workspace& work) {
    void* target;
    if (!direct) {
        const int next = NextSurface(Global<int>(NFS_AT(bss_00982C60)));
        target = Global<void*>(shader_texture_state::SurfaceAddress() + static_cast<unsigned>(next) * 4u);
        At<void*>(&work.texture) = PostprocessTargets::ReadReducedTexture(3);
    } else {
        At<void*>(&work.texture) = PostprocessTargets::ReadReducedTexture(3);
        target = Global<void*>(NFS_AT(bss_00982A28));
    }
    CopyPass(PostprocessTargets::ReadReducedSurface(3));
    CopyPass(target);
    Global<int>(NFS_AT(bss_00982C60)) = NextSurface(Global<int>(NFS_AT(bss_00982C60)));
    return target;
}

void* RectangleBlurRenderer::Begin(void* subject, Workspace& work) {
    using ScreenRectangle = void NFS_THISCALL(void*, float*, float*, float*, float*);
    ::nfs::CodeAt<ScreenRectangle>(0x0073d060)(subject, &work.x, &work.y, &work.width, &work.height);
    void* const effect = ShaderRegistry::ReadVolatile(9);
    Global<void*>(NFS_AT(bss_00982C80)) = effect;
    nfs::render::ScreenRectangle rect{work.x, work.y, work.width, work.height};
    CenterBlurRectangle(rect);
    work.x = rect.x;
    work.y = rect.y;
    EffectCall(effect, 4);
    void* const declaration = At<void*>(effect, 0x4c);
    ::nfs::platform::render::SetVertexDeclaration(Device(), declaration);
    ::nfs::render::BeginMaterialWithXbox360Parameters(static_cast<::nfs::platform::render::Material*>(At<void*>(effect, 0x48)),static_cast<unsigned*>(&work.sample.passes), 0);
    return effect;
}

void RectangleBlurRenderer::ResetMatrices(void* firstView, RenderArguments& arguments,
                                         Workspace& work) {
    unsigned* matrices = At<unsigned*>(firstView);
    for (unsigned i = 0; i < 16; ++i)
        At<unsigned>(work.identity, i * 4u) = i % 5 == 0 ? 0x3f800000u : 0;
    ::nfs::CopyWords(matrices, work.identity, 16);
    MatrixMultiply_7e7d5e(matrices + 32, matrices, matrices + 16);
    // The first multiply may change the view cell or its matrix pointer.
    matrices = At<unsigned*>(arguments.view);
    ::nfs::CopyWords(matrices + 16, work.identity, 16);
    MatrixMultiply_7e7d5e(matrices + 32, matrices, matrices + 16);
    FrameMatrices::Publish(work.identity, 0);
}

void RectangleBlurRenderer::BuildQuad(Workspace& work) {
    Reset_6c0a30(work.quad);
    const float scaleU = ::nfs::frontend::widescreen::ArrestBlurScaleX();
    const float scaleV = Global<float>(NFS_AT(rdata_008AFA04));
    FrontendQuadShape shape;
    __builtin_memcpy(&shape, work.quad, sizeof(shape));
    SetBlurSurfaceQuad({work.x, work.y, work.width, work.height}, scaleU, scaleV, shape);
    __builtin_memcpy(work.quad, &shape, sizeof(shape));
}

void RectangleBlurRenderer::Draw(void* effect, Workspace& work) {
    SetState(::nfs::platform::render::gpu::PipelineProperty::DepthWrite, 0);
    SetState(::nfs::platform::render::gpu::PipelineProperty::DepthTest, 0);
    void* const current = ShaderRegistry::ReadVolatile(9);
    void* const fx = At<void*>(current, 0x48);
    void* const handles = At<void*>(current, 0x44);
    void* const texture = At<void*>(&work.texture);
    ::nfs::platform::render::MaterialSetTexture(static_cast<::nfs::platform::render::Material*>(fx),static_cast<::nfs::platform::render::MaterialParameter*>(At<void*>(handles, 0x22c)), texture);
    ::nfs::render::AlphaState::SetTest(0, 1);
    ::nfs::render::AlphaState::SetBlend(0, 5, 6);
    ::nfs::render::AlphaState::Commit();
    ::nfs::render::FrontendQuadRenderer::Render(work.quad, nullptr, 0);
    EffectCall(effect, 8);
    ::nfs::platform::render::EndMaterial(static_cast<::nfs::platform::render::Material*>(At<void*>(effect, 0x48)));
    Global<unsigned>(NFS_AT(bss_00982C80)) = 0;
    SetState(::nfs::platform::render::gpu::PipelineProperty::DepthWrite, 1);
    SetState(::nfs::platform::render::gpu::PipelineProperty::DepthTest, 1);
}

struct RectangleBlurRendererEntry {
    static __attribute__((noinline, used)) void Render(void* arguments) {
        RectangleBlurRenderer::RenderBorrowed(
            *static_cast<RectangleBlurRenderer::RenderArguments*>(arguments));
    }
};

__attribute__((naked, noinline)) void BlurRectangle_6d49a0(
        [[maybe_unused]] void* view, [[maybe_unused]] unsigned char direct) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tcall %P0\n\t"
                 "lea 4(%%esp),%%esp\n\tret"
                 :: "i"(&RectangleBlurRendererEntry::Render));
}

}  // namespace nfs::render

NFS_BIND_CODE(0x006d49a0, nfs::render::BlurRectangle_6d49a0);
NFS_DIAGNOSTIC_CODE(0x006d49a0, nfs::render::BlurRectangle_6d49a0);

#endif
