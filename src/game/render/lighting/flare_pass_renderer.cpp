#include "game/render/shaders/xbox360_parameters.h"
#include "platform/render_gpu.h"
#include "platform/render/materials.h"
#include "game/render/textures/surface_binding.h"
#include "game/render/shaders/shader_registry.h"
#include "game/render/passes/panel_pass_renderer.h"
#include "game/render/lighting/pooled_flare_renderer.h"
#include "game/render/lighting/vehicle_flare_renderer.h"
#include "game/render/lighting/flare_pass_renderer.h"
#include "game/render/lighting/world_flare_renderer.h"
#include "game/render/scene/scene_view.h"
#include "game/render/passes/effect_draw_queue.h"
#include "platform/render.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/render/textures/white_texture_name.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"


namespace nfs::str {
unsigned Hash(const char* text);
}
namespace nfs::render {

namespace {
template <class T>
volatile T& At(void* base, unsigned offset) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(static_cast<unsigned char*>(base) + offset);
}
template <class T>
volatile T& Global(unsigned address) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(address);
}
template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    void* const table = At<void*>(object, 0);
    return At<Fn*>(table, offset);
}
using PlainFn = void NFS_THISCALL(void* self);
using HashFn = unsigned(const char* text);
using TextureFn = void**(unsigned hash, int one, int zero);
using CopyFn = void(void* target, void* depth);

void* Device() { return NFS_OBJ(bss_00982BDC, .field_00); }
void SetState(::nfs::platform::render::gpu::PipelineProperty which, unsigned value) {
    ::nfs::platform::render::SetPipelineProperty(Device(), which, value);
}
void SetTarget(void* surface) {
    ::nfs::platform::render::SetRenderTarget(Device(), 0u, surface);
}
void SetDepth(void* surface) {
    ::nfs::platform::render::SetDepthSurface(Device(), surface);
}
}  // namespace

void FlarePassRenderer::PrepareTarget(unsigned& material, int& token) {
    SetTarget(NFS_OBJ(bss_00982960));
    if (Global<int>(NFS_AT(data_00901808)) > 0) {
        SetDepth(nullptr);
    }
    void** const info = ::nfs::CodeAt<TextureFn>(0x00503400u)(
        ::nfs::Named<HashFn>(&::nfs::str::Hash)(
            WhiteTextureName()),
        1, 0);
    void* const texture = info[0];
    SetState(::nfs::platform::render::gpu::PipelineProperty::BlendColour, 0xff786482u);
    token = -1;
    material = At<unsigned>(texture, 0x18);
    ::nfs::render::PanelPassRenderer::Render(NFS_OBJ(bss_00982960), 1, &material,
                                 reinterpret_cast<const unsigned*>(&token), 1, 1, 0xe, -1);
    void* drawn;
    if (Global<int>(NFS_AT(data_00901808)) > 0) {
        ::nfs::CodeAt<CopyFn>(0x006d40e0u)(NFS_OBJ(bss_0093E7B8),
                                    NFS_OBJ(bss_0093E7BC, .field_00));
        drawn = NFS_OBJ(bss_0093E7B8);
    } else {
        drawn = NFS_OBJ(bss_00982960);
    }
    SetTarget(drawn);
    SetDepth(NFS_OBJ(bss_00982A2C));
    SetState(::nfs::platform::render::gpu::PipelineProperty::ColourMask, 7u);

}

void FlarePassRenderer::DrawContents(unsigned& material) {
    auto* const kFlares = ::nfs::OpaqueAt<SceneView>(NFS_AT(bss_00919650));
    void* effect = ShaderRegistry::ReadVolatile(17);
    NFS_OBJ(bss_00982C80) = effect;
    Slot<PlainFn>(effect, 0x4)(effect);
    ::nfs::platform::render::SetVertexDeclaration(Device(), At<void*>(effect, 0x4c));
    void* const shader = At<void*>(effect, 0x48);
    ::nfs::render::BeginMaterialWithXbox360Parameters(static_cast<::nfs::platform::render::Material*>(shader),static_cast<unsigned*>(&material), 0u);
    SetState(::nfs::platform::render::gpu::PipelineProperty::DepthTest, 1u);
    SetState(::nfs::platform::render::gpu::PipelineProperty::DepthWrite, 0u);
    WorldFlareRenderer::Render(*kFlares, 0);
    VehicleFlareRenderer::Render(*kFlares, 0, 0);
    PooledFlareRenderer::Render(*kFlares);
    effect = ShaderRegistry::ReadVolatile(17);
    Slot<PlainFn>(effect, 0x8)(effect);
    void* const ended = At<void*>(effect, 0x48);
    ::nfs::platform::render::EndMaterial(static_cast<::nfs::platform::render::Material*>(ended));
    NFS_OBJ(bss_00982C80) = nullptr;

}

void FlarePassRenderer::RestoreTargets(int& token) {
    if (Global<int>(NFS_AT(data_00901808)) > 0) {
        void* const back = NFS_OBJ(bss_00982960);
        ::nfs::platform::render::CopySurface(Device(), NFS_OBJ(bss_0093E7B8), back);
    }
    SetState(::nfs::platform::render::gpu::PipelineProperty::DepthWrite, 1u);
    ::nfs::render::EffectDrawQueue::SortAndFlush();
    SetTarget(SurfaceBindings::ReadBackbuffer().colour);
    SetDepth(SurfaceBindings::ReadBackbuffer().depth);
    ::nfs::platform::render::gpu::Viewport viewport;
    viewport.height = static_cast<unsigned>(SurfaceBindings::ReadBackbuffer().height);
    viewport.width = static_cast<unsigned>(SurfaceBindings::ReadBackbuffer().width);
    viewport.x = 0u;
    viewport.y = 0u;
    viewport.nearDepth = 0.0f;
    viewport.farDepth = 1.0f;
    ::nfs::platform::render::SetViewport(Device(), viewport);
    NFS_OBJ(bss_00982C80) = nullptr;
    Global<unsigned>(NFS_AT(bss_00982A20)) = reinterpret_cast<unsigned>(&SurfaceBindings::Backbuffer());
    if (NFS_OBJ(data_009017FC) == 0u) {
        SetState(::nfs::platform::render::gpu::PipelineProperty::ColourMask, 7u);
        ::nfs::render::PanelPassRenderer::Render(NFS_OBJ(bss_00982A28), 1,
                                     reinterpret_cast<void*>(NFS_AT(bss_0093E7BC)),
                                     reinterpret_cast<const unsigned*>(&token), 1, 2, 2, -1);
    }
}

void FlarePassRenderer::Render() {
    unsigned material;
    int token;
    PrepareTarget(material, token);
    DrawContents(material);
    RestoreTargets(token);
}

// 0x006DAE20: cdecl, no arguments, bare return.
void DrawFlares_6dae20() { FlarePassRenderer::Render(); }

}  // namespace nfs::render

NFS_BIND_CODE(0x006dae20, nfs::render::DrawFlares_6dae20);
NFS_DIAGNOSTIC_CODE(0x006dae20, nfs::render::DrawFlares_6dae20);
