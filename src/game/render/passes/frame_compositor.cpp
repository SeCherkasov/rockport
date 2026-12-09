#if defined(__i386__)
#include "game/render/passes/effect_draw_numeric.h"
#include "platform/render_gpu.h"
#include "core/original_data/shared/audio_frontend_mixed_scalars.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/render/textures/surface_binding.h"
#include "game/render/device/render_pass_publication.h"
#include "game/render/textures/postprocess_targets.h"
#include "game/render/shaders/shader_texture_state.h"
#include "game/render/passes/fullscreen_pass_renderer.h"
#include "game/render/postprocess/surface_filter_kernels.h"
#include "game/render/passes/panel_pass_renderer.h"
#include "game/render/passes/frame_compositor.h"
#include "game/render/passes/effect_draw_queue.h"
#include "game/math/scalar/integer_conversion.h"
#include "platform/render.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::render {

// Native 0x6DC16F reads only the low byte, after the first panel callback.
struct __attribute__((may_alias)) FrameCompositor::RenderArguments {
    unsigned char volatile blend;
    unsigned char padding[3];
};

namespace {

template <class T>
volatile T& Global(unsigned address) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(address);
}

template <class T>
volatile T& At(void* base, unsigned offset) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(static_cast<unsigned char*>(base) + offset);
}


void* Device() {
    return NFS_OBJ(bss_00982BDC, .field_00);
}

void* CurrentSurface(unsigned table) {
    return Global<void*>(table + Global<int>(NFS_AT(bss_00982C60)) * 4);
}

}  // namespace

void FrameCompositor::Render(bool blend) {
    RenderArguments arguments{static_cast<unsigned char>(blend), {}};
    RenderBorrowed(arguments);
}

void FrameCompositor::RenderBorrowed(RenderArguments& arguments) {
    static_assert(sizeof(RenderArguments) == 4);
    FilterFrame();
    int token = -1;
    SetTextureFactor();
    ComposeSurfaces(arguments, token);
    RestoreBackbuffer();
}

void FrameCompositor::FilterFrame() {
    ::nfs::render::FullscreenPassRenderer::RenderTaps(
        PostprocessTargets::ReadReducedSurface(0),
        PostprocessTargets::ReadReducedTexture(2),
        1,
        &SurfaceFilterKernels::QuarterWeight(),
        1u);
    for (int index = 0; index < Global<int>(NFS_AT(data_008F9474)); ++index) {
        ::nfs::render::FullscreenPassRenderer::RenderTaps(
        PostprocessTargets::ReadReducedSurface(1),
        PostprocessTargets::ReadReducedTexture(0),
        4,
        SurfaceFilterKernels::HorizontalBlur(),
        0u);
        ::nfs::render::FullscreenPassRenderer::RenderTaps(
        PostprocessTargets::ReadReducedSurface(0),
        PostprocessTargets::ReadReducedTexture(1),
        4,
        SurfaceFilterKernels::VerticalBlur(),
        0u);
    }
}

void FrameCompositor::SetTextureFactor() {
    void* const view = NFS_OBJ(bss_00919650, .field_64);
    const unsigned factor = At<int>(view, 0x30) != 0
        ? CompositorBlendColour(true, At<float>(view, 0x140), LiveRenderPass().blendScale, false)
        : CompositorBlendColour(false, 0, 0, Global<int>(NFS_AT(data_00901828)) != 0);
    void* device = Device();
    ::nfs::platform::render::SetPipelineProperty(device, ::nfs::platform::render::gpu::PipelineProperty::BlendColour, factor);
}

void FrameCompositor::DrawSurface(void* surface, bool tinted, int& token) {
    const void* const table = tinted ? reinterpret_cast<void*>(NFS_AT(bss_0093E7BC))
                                     : PostprocessTargets::ReducedTextures();
    PanelPassRenderer::Render(surface, 1, table,
        reinterpret_cast<const unsigned*>(&token), 1, tinted ? 2 : 0xe, 2, ~0u);
}

void FrameCompositor::ComposeSurfaces(RenderArguments& arguments, int& token) {
    int tint = Global<int>(NFS_AT(data_009017E0));
    if (tint != 0) {
        DrawSurface(NFS_OBJ(bss_00982960), false, token);
        tint = Global<int>(NFS_AT(data_009017E0));
    }
    if (arguments.blend != 0) {
        if (Global<int>(NFS_AT(bss_00982C60)) == -1) {
            DrawSurface(NFS_OBJ(bss_00982A28), false, token);
        } else {
            DrawSurface(CurrentSurface(shader_texture_state::SurfaceAddress()), tint != 0, token);
            FullscreenPassRenderer::RenderTaps(
                NFS_OBJ(bss_00982A28), CurrentSurface(shader_texture_state::TextureAddress()), 1,
                &SurfaceFilterKernels::Copy(), 0);
        }
    } else {
        DrawSurface(CurrentSurface(shader_texture_state::SurfaceAddress()), tint != 0, token);
    }
}

void FrameCompositor::RestoreBackbuffer() {
    ::nfs::render::EffectDrawQueue::SortAndFlush();
    void* device = Device();
    ::nfs::platform::render::SetRenderTarget(device, 0u, SurfaceBindings::ReadBackbuffer().colour);
    device = Device();
    ::nfs::platform::render::SetDepthSurface(device, SurfaceBindings::ReadBackbuffer().depth);
    ::nfs::platform::render::gpu::Viewport viewport;
    viewport.x = 0u;
    viewport.y = 0u;
    viewport.width = static_cast<unsigned>(SurfaceBindings::ReadBackbuffer().width);
    viewport.height = static_cast<unsigned>(SurfaceBindings::ReadBackbuffer().height);
    viewport.nearDepth = 0.0f;
    viewport.farDepth = 1.0f;
    device = Device();
    ::nfs::platform::render::SetViewport(device, viewport);
    Global<unsigned>(NFS_AT(bss_00982A20)) = reinterpret_cast<unsigned>(&SurfaceBindings::Backbuffer());
    Global<unsigned>(NFS_AT(bss_00982C80)) = 0u;
}

struct FrameCompositorEntries {
    __attribute__((used, noinline)) static void Render(void* arguments) {
        FrameCompositor::RenderBorrowed(
            *static_cast<FrameCompositor::RenderArguments*>(arguments));
    }
};

// Keep the physical caller cell until the first panel has finished.
__attribute__((naked, noinline)) void Composite_6dc040([[maybe_unused]] bool blend) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tcall %P0\n\t"
                 "lea 4(%%esp),%%esp\n\tret"
                 :: "i"(&FrameCompositorEntries::Render));
}

}  // namespace nfs::render

NFS_BIND_CODE(0x006dc040, nfs::render::Composite_6dc040);
NFS_DIAGNOSTIC_CODE(0x006dc040, nfs::render::Composite_6dc040);

#endif
