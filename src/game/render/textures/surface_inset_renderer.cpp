#include "game/render/shaders/xbox360_parameters.h"
#include "platform/render_gpu.h"
#include "platform/render/materials.h"
#include "game/render/textures/surface_binding.h"
#include "game/render/scene/scene_view.h"
#include "game/render/textures/postprocess_targets.h"
#include "game/render/shaders/shader_texture_state.h"
#include "game/render/shaders/shader_registry.h"
#include "game/render/textures/cube_map_targets.h"
#include "game/render/textures/road_reflection_targets.h"
#include "game/render/lighting/shadow_targets.h"
#include "game/render/scene/frame_matrices.h"
#include "game/render/device/render_state.h"
#include "game/render/shaders/alpha_state.h"
#include "game/render/passes/frontend_quad_renderer.h"
#include "game/render/textures/surface_inset_renderer.h"
#include "game/render/passes/effect_draw_queue.h"
#include "platform/render.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <cstddef>

namespace nfs::render {
void* NFS_THISCALL Reset_6c0a30(void* self);
void* NFS_STDCALL MatrixMultiply_7e7d5e(void* out, const void* first, const void* second);

struct SurfaceInsetRenderer::Workspace {
    unsigned char unknown00[0x10];
    unsigned identity[16];
    unsigned unknown50;
    ::nfs::platform::render::gpu::Viewport viewport;
    unsigned passes;
    unsigned char quad[0x94];
};

namespace {

template <class T>
volatile T& At(void* base, unsigned offset = 0) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
volatile T& Global(unsigned address) { return At<T>(reinterpret_cast<void*>(address)); }

void* Device() { return Global<void*>(NFS_AT(bss_00982BDC)); }
void SetState(::nfs::platform::render::gpu::PipelineProperty state, unsigned value) {
    ::nfs::platform::render::SetPipelineProperty(Device(), state, value);
}
using ShaderCallback = void NFS_THISCALL(void* shader);
void NotifyShader(void* shader, unsigned slot) {
    auto* callback = At<ShaderCallback*>(At<void*>(shader), slot);
    callback(shader);
}

}  // namespace

void SurfaceInsetRenderer::PrepareView(Workspace& work) {
    RenderState::ApplyDefaults();
    EffectDrawQueue::SortAndFlush();
    void* const target = SurfaceBindings::ReadBackbuffer().colour;
    ::nfs::platform::render::SetRenderTarget(Device(), 0, target);
    void* const depth = SurfaceBindings::ReadBackbuffer().depth;
    ::nfs::platform::render::SetDepthSurface(Device(), depth);
    work.viewport.height = static_cast<unsigned>(SurfaceBindings::ReadBackbuffer().height);
    work.viewport.width = static_cast<unsigned>(SurfaceBindings::ReadBackbuffer().width);
    void* const device = Device();
    work.viewport.x = 0;
    work.viewport.y = 0;
    work.viewport.nearDepth = 0.0f;
    work.viewport.farDepth = 1.0f;
    ::nfs::platform::render::SetViewport(device, work.viewport);
    ResetMatrices(work);
    Reset_6c0a30(work.quad);
    SetCorners(work, 0, 0x43960000);
    SetState(::nfs::platform::render::gpu::PipelineProperty::DepthWrite, 0);
    SetState(::nfs::platform::render::gpu::PipelineProperty::DepthTest, 0);
}

void SurfaceInsetRenderer::ResetMatrices(Workspace& work) {
    auto* const first = static_cast<unsigned*>(SceneViewRegistry::Data()[0].platform);
    Global<unsigned>(NFS_AT(bss_00982A20)) = reinterpret_cast<unsigned>(&SurfaceBindings::Backbuffer());
    Global<unsigned>(NFS_AT(bss_00982C80)) = 0;
    for (unsigned i = 0; i != 16; ++i)
        At<unsigned>(work.identity, i * 4u) = i % 5 == 0 ? 0x3f800000u : 0;
    ::nfs::CopyWords(first, work.identity, 16);
    MatrixMultiply_7e7d5e(first + 32, first, first + 16);
    auto* const second = static_cast<unsigned*>(SceneViewRegistry::Data()[0].platform);
    ::nfs::CopyWords(second + 16, work.identity, 16);
    MatrixMultiply_7e7d5e(second + 32, second, second + 16);
}

void SurfaceInsetRenderer::SetCorners(Workspace& work, unsigned left, unsigned right) {
    At<unsigned>(work.quad, 0) = left;
    At<unsigned>(work.quad, 4) = 0;
    At<unsigned>(work.quad, 16) = right;
    At<unsigned>(work.quad, 20) = 0;
    At<unsigned>(work.quad, 32) = right;
    At<unsigned>(work.quad, 36) = 0x43480000;
    At<unsigned>(work.quad, 48) = left;
    At<unsigned>(work.quad, 52) = 0x43480000;
}

void* SurfaceInsetRenderer::SelectTexture() {
    const unsigned selection = Global<unsigned>(NFS_AT(bss_00982B18));
    void* const fallback = Global<void*>(NFS_AT(bss_0093E7BC));
    if (selection >= 1 && selection <= 6) {
        void* const destination = Global<void*>(NFS_AT(bss_00982A18));
        const volatile CubeMapTargetSlots& slots = CubeMapTargets::Slots();
        void* const source = slots.faceSurfaces[selection - 1];
        ::nfs::platform::render::CopySurface(Device(), source, destination);
        return Global<void*>(NFS_AT(bss_00982A14));
    }
    switch (selection) {
    case 7: return ShadowTargets::LiveSlots().colourTexture;
    case 8: return nullptr;
    case 9: return RoadReflectionTargets::LiveSlots().primaryTexture;
    case 10: return PostprocessTargets::ReadReducedTexture(0);
    case 11: return PostprocessTargets::ReadReducedTexture(1);
    case 12: return PostprocessTargets::ReadReducedTexture(2);
    case 13: return Global<void*>(shader_texture_state::TextureAddress());
    case 14: return Global<void*>(shader_texture_state::TextureAddress(1));
    default: return fallback;
    }
}

void SurfaceInsetRenderer::Draw(void* texture, Workspace& work) {
    void* const shader = ShaderRegistry::ReadVolatile(9);
    Global<void*>(NFS_AT(bss_00982C80)) = shader;
    NotifyShader(shader, 4);
    void* const declaration = At<void*>(shader, 0x4c);
    ::nfs::platform::render::SetVertexDeclaration(Device(), declaration);
    ::nfs::render::BeginMaterialWithXbox360Parameters(static_cast<::nfs::platform::render::Material*>(At<void*>(shader, 0x48)),static_cast<unsigned*>(&work.passes), 0);
    FrameMatrices::Publish(work.identity, 0);
    void* const current = ShaderRegistry::ReadVolatile(9);
    void* const effect = At<void*>(current, 0x48);
    void* const handle = At<void*>(At<void*>(current, 0x44), 0x22c);
    ::nfs::platform::render::MaterialSetTexture(static_cast<::nfs::platform::render::Material*>(effect),static_cast<::nfs::platform::render::MaterialParameter*>(handle), texture);
    ::nfs::render::AlphaState::SetTest(0, 1);
    ::nfs::render::AlphaState::SetBlend(0, 5, 6);
    ::nfs::render::AlphaState::Commit();
    SetCorners(work, 0x43aa0000, 0x44200000);
    ::nfs::render::FrontendQuadRenderer::Render(work.quad, nullptr, 0);
    void* const finished = ShaderRegistry::ReadVolatile(9);
    NotifyShader(finished, 8);
    ::nfs::platform::render::EndMaterial(static_cast<::nfs::platform::render::Material*>(At<void*>(finished, 0x48)));
    Global<unsigned>(NFS_AT(bss_00982C80)) = 0;
    SetState(::nfs::platform::render::gpu::PipelineProperty::DepthWrite, 1);
    SetState(::nfs::platform::render::gpu::PipelineProperty::DepthTest, 1);
}

void SurfaceInsetRenderer::Render() {
    static_assert(offsetof(Workspace, identity) == 0x10);
    static_assert(offsetof(Workspace, viewport) == 0x54);
    static_assert(offsetof(Workspace, passes) == 0x6c);
    static_assert(offsetof(Workspace, quad) == 0x70);
    static_assert(sizeof(Workspace) == 0x104);
    alignas(16) Workspace work;
    PrepareView(work);
    void* const texture = SelectTexture();
    if (texture != nullptr) Draw(texture, work);
}

void DrawSurfaceInset_6d0ea0() { SurfaceInsetRenderer::Render(); }

}  // namespace nfs::render

NFS_BIND_CODE(0x006d0ea0, nfs::render::DrawSurfaceInset_6d0ea0);
NFS_DIAGNOSTIC_CODE(0x006d0ea0, nfs::render::DrawSurfaceInset_6d0ea0);
