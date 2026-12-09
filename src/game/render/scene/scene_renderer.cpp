#include "game/render/shaders/xbox360_parameters.h"
#include "game/render/shaders/xbox360_material_parameters.h"
#include "game/render/profiles/graphics_profile_runtime.h"
#include "game/render/textures/cube_map_targets.h"
#include "platform/render_gpu.h"
#include "platform/render/native.h"
#include "platform/runtime_cleanup.h"
#include "platform/render/materials.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/runtime/flow/manager.h"
#include "game/message/original_data/nis_pixelation_gate.h"
#include "game/render/device/occlusion_queries.h"
#include "game/render/device/render_pass_publication.h"
#include "game/render/lighting/sky_lighting_state.h"
#include "game/render/lighting/xbox360_environment.h"
#include "game/render/textures/surface_binding.h"
#include "game/render/shaders/shader_registry.h"
#include "game/render/scene/frame_render_flags.h"
#include "game/render/scene/frame_matrices.h"
#include "game/world/render/view_notifications.h"
#include "game/world/scenery/grandscenerycullinfo.h"
#include "game/world/effects/skid_clan.h"
#include "game/render/device/render_state.h"
#include "game/render/particles/particle_renderer.h"
#include "game/render/particles/emittersystem.h"
#include "game/render/lighting/sun_flare_renderer.h"
#include "game/render/passes/frame_compositor.h"
#include "game/world/scenery/scenery_renderer.h"
#include "game/render/postprocess/colour_grading_renderer.h"
#include "game/render/postprocess/colour_treatment_renderer.h"
#include "game/render/postprocess/visual_treatment.h"
#include "game/render/postprocess/xbox360_renderer.h"
#include "game/render/passes/tinted_surface_renderer.h"
#include "game/render/passes/screen_quad_renderer.h"
#include "game/render/scene/render_target_selector.h"
#include "game/render/lighting/shadow_pass_renderer.h"
#include "game/render/postprocess/motion_blur_renderer.h"
#include "game/render/postprocess/rectangle_blur_renderer.h"
#include "game/render/postprocess/rain_drop_renderer.h"
#include "game/render/postprocess/surface_filter_passes.h"
#include "game/render/passes/blended_pass_renderer.h"
#include "game/render/lighting/pooled_flare_renderer.h"
#include "game/render/lighting/vehicle_flare_renderer.h"
#include "game/render/lighting/flare_pass_renderer.h"
#include "game/render/lighting/world_flare_renderer.h"
#include "game/render/scene/scene_renderer.h"
#include "game/render/scene/model_renderer.h"
#include "game/render/scene/frontend_scene_renderer.h"
#include "game/render/scene/sky_renderer.h"
#include "game/render/passes/effect_draw_queue.h"
#include "game/render/scene/world_scene_renderer.h"
#include "core/config.h"
#include "platform/render.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/render/scene/scene_view.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/render/shaders/shader_types.h"

namespace nfs::render::frame_render_flags {
constinit unsigned char environmentViewsNeedClear{};
constinit unsigned char skyLayerUsesSinglePass{};
}  // namespace nfs::render::frame_render_flags

namespace nfs::render {
}  // namespace nfs::render

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::ai {
void Publish_41ad20(void* owner);
}  // namespace nfs::ai
namespace nfs::attrib {
void NFS_THISCALL PublishBlendedSkyState_769580(void* self, float key);
void PublishFogConstants_6d6cf0();
}  // namespace nfs::attrib
namespace nfs::frontend {
void NFS_THISCALL Spawn_7a2200(void* self, unsigned select);
}  // namespace nfs::frontend
namespace nfs::math {
void NFS_THISCALL AdvanceSkyPhase_769360(void* self);
void PublishRunBlend();
}  // namespace nfs::math
namespace nfs::render {
void PreDisplay_504c50();
}  // namespace nfs::render
namespace nfs::world {
int AmIinATunnel(const void* owner, int strict);
int NFS_THISCALL PublishRoadSample_753d90(void* self, void* request, void*);
void NFS_THISCALL IVisualTreatment_Update(void* self, void* subject);
void NFS_THISCALL StepLevels_758100(void* self);
void NFS_THISCALL UpdateScreenPoint_73d0c0(void* self);
}  // namespace nfs::world

// Render, zSim.obj.

// The frame's scene pass, 0x006DE300.

namespace nfs::render {

struct SceneCullingWorkspace {
    alignas(16) world::GrandSceneryCullInfo submissions;
};
static_assert(sizeof(SceneCullingWorkspace) == 0x9d0);

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

inline long double Wide(float value) { return value; }

constexpr auto kCurrentShaderAddress = NFS_DATA_LOCATION(bss_00982C80);
constexpr auto kDeviceAddress = NFS_DATA_LOCATION(bss_00982BDC);
constexpr auto kMainViewAddress = NFS_DATA_LOCATION(bss_00919650);

// The renderer objects' own slots +0x04 and +0x08 (thiscall), and the
// COM calls: IDirect3DDevice9 +0x94 SetRenderTarget, +0x9C
// SetDepthStencilSurface, +0xBC SetViewport, +0xE4 SetRenderState, +0x104
// SetTexture, +0x15C SetVertexDeclaration; ID3DXEffect +0x68 SetInt, +0xFC
// Begin, +0x10C End. The COM ones take the interface as the first stack
// word and clean up themselves.
using ShaderCallback = void NFS_THISCALL(void* self);

// Callees, each checked against its own `ret` and the declaration of its
// replacement in src/.
using VoidFunction = void();
// 0x006CFCE0 answers in eax; the named seats drop it.
using TunnelQuery = int(const void* owner, int strict);
using ObjectUpdate = void NFS_THISCALL(void* self);
using PublishSkyState = void NFS_THISCALL(void* self, float key);
using RenderViewStage = void(void* view, int value);
using RenderView = void(void* view);
using SampleRoad = int NFS_THISCALL(void* self, void* request,
                                        void* unused);
using VisitCullObjects = void NFS_THISCALL(void* self, void* key,
                                          void* visit);
using FindGarage = void*();
using RenderGarage = void NFS_THISCALL(void* self, unsigned select);
using RenderQuad = void(void* record, void* second, void* third,
                          void* fourth);
using RenderObject = void NFS_THISCALL(void* self, void* view);

void FlushDraws() { ::nfs::render::EffectDrawQueue::SortAndFlush(); }

void SetPipelineProperty(::nfs::platform::render::gpu::PipelineProperty state, unsigned value) {
    void* const device = Global<void*>(NFS_LOCATION_ADDRESS(kDeviceAddress));
    ::nfs::platform::render::SetPipelineProperty(device, state, value);
}

// The renderer held at `holder` becomes current and begins its effect,
// exactly as the original writes it out inline each time.
void BeginShader(ShaderRegistry::Slot const* holder) {
    void* const view = *holder;
    Global<void*>(NFS_LOCATION_ADDRESS(kCurrentShaderAddress)) = view;
    Slot<ShaderCallback>(view, 0x4u)(view);
    void* const device = Global<void*>(NFS_LOCATION_ADDRESS(kDeviceAddress));
    ::nfs::platform::render::SetVertexDeclaration(device, At<void*>(view, 0x4cu));
    void* const effect = At<void*>(view, __builtin_offsetof(::nfs::render::ShaderBase, material));
    unsigned passes;
    ::nfs::render::BeginMaterialWithXbox360Parameters(static_cast<::nfs::platform::render::Material*>(effect),static_cast<unsigned*>(&passes), 0u);
}

// The holder is read again, its +0x08 slot runs and the effect ends. The
// current renderer is cleared by the caller where the original clears it.
void EndShader(ShaderRegistry::Slot const* holder) {
    void* const view = *holder;
    Slot<ShaderCallback>(view, 0x8u)(view);
    void* const effect = At<void*>(view, __builtin_offsetof(::nfs::render::ShaderBase, material));
    ::nfs::platform::render::EndMaterial(static_cast<::nfs::platform::render::Material*>(effect));
}

// SetInt on the effect of the renderer at `holder`, with the handle kept at
// `handle` of the object at its +0x44.
void SetShaderInt(ShaderRegistry::Slot const* holder, unsigned handle, int value) {
    void* const view = *holder;
    void* const effect = At<void*>(view, __builtin_offsetof(::nfs::render::ShaderBase, material));
    void* const name = At<void*>(At<void*>(view, 0x44u), handle);
    ::nfs::platform::render::MaterialSetInt(static_cast<::nfs::platform::render::Material*>(effect),static_cast<::nfs::platform::render::MaterialParameter*>(name), value);
}


// Render target 0 and the depth surface of `target`, and a viewport of
// its +0x14 by +0x18 at the origin, depth 0..1.
void BindRenderTarget(void* target) {
    FlushDraws();
    void* device = Global<void*>(NFS_LOCATION_ADDRESS(kDeviceAddress));
    ::nfs::platform::render::SetRenderTarget(device, 0u, At<void*>(target, 0x8u));
    device = Global<void*>(NFS_LOCATION_ADDRESS(kDeviceAddress));
    ::nfs::platform::render::SetDepthSurface(device, At<void*>(target, 0xcu));
    ::nfs::platform::render::gpu::Viewport viewport;
    viewport.width = At<unsigned>(target, 0x14u);
    viewport.height = At<unsigned>(target, 0x18u);
    device = Global<void*>(NFS_LOCATION_ADDRESS(kDeviceAddress));
    viewport.x = 0u;
    viewport.y = 0u;
    viewport.nearDepth = 0.0f;
    viewport.farDepth = 1.0f;
    ::nfs::platform::render::SetViewport(device, viewport);
}

// The five words from 0x008FADE0 that 0x006DB310 and 0x006E2F50 are free
// to change; the original saves and restores them around the call.
struct SkyBlendState {
    unsigned e0, f0, f4, f8, fc;
};

SkyBlendState SaveSkyBlend() {
    SkyBlendState saved;
    saved.f8 = NFS_OBJ(data_008FADF8);
    saved.fc = Global<unsigned>(NFS_AT(data_008FADFC));
    saved.e0 = Global<unsigned>(NFS_AT(data_008FADE0));
    saved.f0 = NFS_OBJ(data_008FADF0);
    saved.f4 = NFS_OBJ(data_008FADF4);
    return saved;
}

void RestoreSkyBlend(const SkyBlendState& saved) {
    NFS_OBJ(data_008FADF0) = saved.f0;
    NFS_OBJ(data_008FADF4) = saved.f4;
    NFS_OBJ(data_008FADF8) = saved.f8;
    Global<unsigned>(NFS_AT(data_008FADFC)) = saved.fc;
    Global<unsigned>(NFS_AT(data_008FADE0)) = saved.e0;
}

// The blend at +0x64 of the camera 0x009B392C, published at 0x008FADE0 for
// one composite of `view` in mode 3: the byte at +0x40 of 0x0093DEC4 picks
// between that blend and a half. The float is moved as its bits: the
// original's `fld`/`fst`/`fstp` of a loaded float changes nothing else.
void DrawSkyWithCameraBlend(void* view) {
    const unsigned blend = At<unsigned>(::nfs::render::CurrentSkyLightingState(), 0x64u);
    const SkyBlendState saved = SaveSkyBlend();
    Global<unsigned>(NFS_AT(data_008FADE0)) = blend;
    const unsigned weight =
        At<unsigned char>(ShaderRegistry::Read(19), 0x40u) != 0u
            ? blend
            : 0x3f000000u;
    ::nfs::render::SkyRenderer::PrepareLayer(static_cast<::nfs::render::SceneView*>(view), 3,
        __builtin_bit_cast(float, weight));
    FlushDraws();
    RestoreSkyBlend(saved);
}

}  // namespace

// Native scene-pass witness: 0x006DE300 (cdecl, no arguments).
void SceneRenderer::PrepareFrame(SceneCullingWorkspace& workspace) {

    if (Global<int>(NFS_AT(data_009017D0)) == 0) {
        NFS_OBJ(bss_00982BA0) = 1u;
    }
    const bool flare = Global<int>(NFS_AT(bss_00982B34)) != 0;
    NFS_OBJ(bss_00982B9C) = 0u;
    if (flare) {
        NFS_OBJ(bss_00982B9C) = 0x800u;
    }
    const int tunnel = ::nfs::Named<TunnelQuery>(&::nfs::world::AmIinATunnel)(
        reinterpret_cast<const void*>(NFS_LOCATION_ADDRESS(kMainViewAddress)), 1);
    Global<int>(NFS_AT(bss_00982BA4)) = tunnel;
    if (tunnel != 0) {
        const long double wide = Wide(NFS_OBJ(data_008F9340)) *
                                     NFS_OBJ(bss_00925970) +
                                 NFS_OBJ(bss_00982BA8);
        NFS_OBJ(bss_00982BA8) = static_cast<float>(wide);
        // 0x006DE377 NOP + 0x006DE37F zero: tunnel fade stays zero.
        NFS_OBJ(bss_00982BA8) = 0.0f;
    } else {
        const long double wide =
            Wide(NFS_OBJ(bss_00982BA8)) -
            Wide(NFS_OBJ(data_008F9344)) *
                NFS_OBJ(bss_00925970);
        NFS_OBJ(bss_00982BA8) = static_cast<float>(wide);
        if (wide < NFS_OBJ(sharedFloatZero)) {
            NFS_OBJ(bss_00982BA8) = 0.0f;
        }
    }
    Global<unsigned>(NFS_AT(data_008EC2B8)) = Global<int>(NFS_AT(data_00901830)) == 0 ? 1u : 0u;
    ::nfs::Named<VoidFunction>(&::nfs::attrib::PublishFogConstants_6d6cf0)();
    Global<void*>(NFS_LOCATION_ADDRESS(kCurrentShaderAddress)) = nullptr;
    ::nfs::Named<VoidFunction>(&::nfs::render::PreDisplay_504c50)();
    ::nfs::Named<ObjectUpdate>(&::nfs::math::AdvanceSkyPhase_769360)(::nfs::render::CurrentSkyLightingState());
    ::nfs::Named<VoidFunction>(&::nfs::math::PublishRunBlend)();
    workspace.submissions.viewCount = 0;
    workspace.submissions.RebuildFromViews();

}

bool SceneRenderer::RenderPlanarReflection(SceneCullingWorkspace& workspace) {
    void* const cull = &workspace.submissions;
    ::nfs::render::SceneView* const firstView = reinterpret_cast<::nfs::render::SceneView*>(NFS_AT(bss_009197A0));
    if (Global<int>(NFS_AT(data_009017D4)) != 0) {
        // 0x006DE40F: the mode word is written before either early return.
        const bool enabled = NFS_OBJ(bss_009197A0, .field_08) != 0u;
        void* const target = NFS_OBJ(bss_009197A0, .field_60);
        PublishedRenderPass().tintMode = 3u;
        if (!enabled || At<int>(target, 0x10u) == 0) {
            return false;
        }
        RenderTargetSelector::Select(target, 1);
        ::nfs::Named<PublishSkyState>(&::nfs::attrib::PublishBlendedSkyState_769580)(
            ::nfs::render::CurrentSkyLightingState(),
            At<float>(NFS_OBJ(bss_009197A0, .field_68), 0x290u));
        const SkyBlendState saved = SaveSkyBlend();
        Global<unsigned>(NFS_AT(data_008FADE0)) = NFS_OBJ(data_008F92E0);
        const unsigned weight =
            At<unsigned char>(ShaderRegistry::Read(19), 0x40u) != 0u
                ? NFS_OBJ(data_008F92E0)
                : NFS_OBJ(data_008F92E0);
        ::nfs::render::SkyRenderer::PrepareLayer(firstView, 4, __builtin_bit_cast(float, weight));
        FlushDraws();
        RestoreSkyBlend(saved);
        FlushDraws();
        if (Global<int>(NFS_AT(data_009017D4)) > 1 &&
            At<float>(NFS_OBJ(bss_00919650, .field_68), 0x36a0u) >
                NFS_OBJ(earlySharedFloat0p01)) {
            ::nfs::world::SceneryRenderer::Render(
                *static_cast<::nfs::world::GrandSceneryCullInfo*>(cull), *firstView, 8u);
            BeginShader(ShaderRegistry::Cell(17));
            ::nfs::world::NotifyRenderViewListeners(firstView, 1);
            EndShader(ShaderRegistry::Cell(17));
            Global<void*>(NFS_LOCATION_ADDRESS(kCurrentShaderAddress)) = nullptr;
        }
        FlushDraws();
        if (Global<int>(NFS_AT(publishedGameFlow, __builtin_offsetof(::nfs::game::GameFlowManager, state))) == 6 && Global<int>(NFS_AT(data_009017D4)) == 3 &&
            At<float>(NFS_OBJ(bss_00919650, .field_68), 0x36a0u) >
                NFS_OBJ(earlySharedFloat0p01)) {
            SurfaceFilterPasses::FilterPair();
        }
        BeginShader(ShaderRegistry::Cell(17));
        if (Global<int>(NFS_AT(data_009017E4)) != 0) {
            WorldFlareRenderer::Render(*firstView, 2);
            VehicleFlareRenderer::Render(*firstView, 1, 0);
            PooledFlareRenderer::Render(*firstView);
        }
        EndShader(ShaderRegistry::Cell(17));
        Global<void*>(NFS_LOCATION_ADDRESS(kCurrentShaderAddress)) = nullptr;
    }

    return true;
}

void SceneRenderer::RenderEnvironmentViews(SceneCullingWorkspace& workspace) {
    ::nfs::platform::render::native::SetPerfPass(Global<void*>(NFS_LOCATION_ADDRESS(kDeviceAddress)), ::nfs::platform::perf::Pass::Reflection);
    ScopedXbox360DynamicEnvironment environmentPhase(
        Global<void*>(NFS_LOCATION_ADDRESS(kDeviceAddress)));
    void* const cull = &workspace.submissions;
    constexpr unsigned kFirstFace = SceneViewRegistry::FirstCubeFace;
    constexpr unsigned kFaceCount = 6;
    static_assert(kFirstFace + kFaceCount <= SceneViewRegistry::Count);
    SceneView* const faces = SceneViewRegistry::Data() + kFirstFace;
    if (Global<int>(NFS_AT(data_009017B8)) != 0) {
        ::nfs::render::frame_render_flags::EnvironmentViewsNeedClear() = 1u;
        PublishedRenderPass().tintMode = 3u;
        if (Global<int>(NFS_AT(publishedGameFlow, __builtin_offsetof(::nfs::game::GameFlowManager, state))) == 6) {
            if (Xbox360DynamicEnvironmentActive() && !CubeMapTargets::PrepareSamplingSnapshot()) {
                profiles::FailGraphicsProfileRuntime(
                    Global<void*>(NFS_LOCATION_ADDRESS(kDeviceAddress)),
                    "dynamic environment sampling snapshot failed");
                PublishedRenderPass().tintMode = 2u;
                return;
            }
            for (unsigned face = 0; face < kFaceCount; ++face) {
                SceneView* const view = &faces[face];
                if (view->enabled == 0u) {
                    continue;
                }
                void* const target = view->unknown60;
                if (At<int>(target, 0x10u) == 0) {
                    continue;
                }
                RenderTargetSelector::Select(target, 1);
                ::nfs::Named<PublishSkyState>(&::nfs::attrib::PublishBlendedSkyState_769580)(
                    ::nfs::render::CurrentSkyLightingState(),
                    At<float>(view->unknown68, 0x290u));
                SetPipelineProperty(::nfs::platform::render::gpu::PipelineProperty::DepthTest, 0u);
                SetPipelineProperty(::nfs::platform::render::gpu::PipelineProperty::DepthWrite, 0u);
                RenderState::ClearTextures();
                if (Global<int>(NFS_AT(publishedGameFlow, __builtin_offsetof(::nfs::game::GameFlowManager, state))) == 6) {
                    DrawSkyWithCameraBlend(view);
                }
                SetPipelineProperty(::nfs::platform::render::gpu::PipelineProperty::DepthWrite, 1u);
                SetPipelineProperty(::nfs::platform::render::gpu::PipelineProperty::DepthTest, 1u);
                FlushDraws();
                if (Global<int>(NFS_AT(data_009017BC)) != 0) {
                    ::nfs::world::SceneryRenderer::Render(
                        *static_cast<::nfs::world::GrandSceneryCullInfo*>(cull),
                        *view, 0u);
                } else if (Global<int>(NFS_AT(data_00901830)) < 2) {
                    ::nfs::world::SceneryRenderer::Render(
                        *static_cast<::nfs::world::GrandSceneryCullInfo*>(cull),
                        *view, 0x1000u);
                }
                FlushDraws();
                // X360Stuff DrawCarsInCubemaps (0x100326C0), called at
                // 0x006DE7CA: CarsInAllCubemapFaces=0 draws only rear face20.
                if (xbox360_environment::ActiveGraphicsProfile() == GraphicsProfile::Xbox360 &&
                    view->index == 20) {
                    BeginShader(ShaderRegistry::Cell(17));
                    ::nfs::world::NotifyRenderViewListeners(view, 0);
                    EndShader(ShaderRegistry::Cell(17));
                    Global<void*>(NFS_LOCATION_ADDRESS(kCurrentShaderAddress)) = nullptr;
                    FlushDraws();
                }
                BeginShader(ShaderRegistry::Cell(17));
                if (Global<int>(NFS_AT(data_009017E4)) != 0) {
                    WorldFlareRenderer::Render(*view, 1);
                    PooledFlareRenderer::Render(*view);
                    VehicleFlareRenderer::Render(*view, 0, 1);
                }
                EndShader(ShaderRegistry::Cell(17));
                Global<void*>(NFS_LOCATION_ADDRESS(kCurrentShaderAddress)) = nullptr;
            }
        }
    } else if (::nfs::render::frame_render_flags::EnvironmentViewsNeedClear() != 0u) {
        for (unsigned face = 0; face < kFaceCount; ++face) {
            RenderTargetSelector::Select(faces[face].unknown60, 2);
        }
        ::nfs::render::frame_render_flags::EnvironmentViewsNeedClear() = 0u;
    }

    FlushDraws();
    PublishedRenderPass().tintMode = 2u;
    SetPipelineProperty(::nfs::platform::render::gpu::PipelineProperty::DepthWrite, 1u);
    SetPipelineProperty(::nfs::platform::render::gpu::PipelineProperty::DepthTest, 1u);

}

void SceneRenderer::RenderRearView(SceneCullingWorkspace& workspace) {
    ::nfs::platform::render::native::SetPerfPass(Global<void*>(NFS_LOCATION_ADDRESS(kDeviceAddress)), ::nfs::platform::perf::Pass::RearView);
    void* const cull = &workspace.submissions;
    ::nfs::render::SceneView* const mirror = reinterpret_cast<::nfs::render::SceneView*>(NFS_AT(bss_00919730));
    // CubemapRVM=1 skips the separate mirror scene (ASI 0x006DE8C7..EB01).
    if (xbox360_environment::ActiveGraphicsProfile() != GraphicsProfile::Xbox360 &&
        NFS_OBJ(bss_00919730, .field_08) != 0u) {
        RenderTargetSelector::Select(
            &SurfaceBindings::RearView(), 1);
        DrawSkyWithCameraBlend(mirror);
        FlushDraws();
        ::nfs::world::SceneryRenderer::Render(
            *static_cast<::nfs::world::GrandSceneryCullInfo*>(cull), *mirror, 1u);
        ::nfs::world::NotifyRenderViewListeners(mirror, 0);
        BeginShader(ShaderRegistry::Cell(17));
        if (Global<int>(NFS_AT(data_009017E4)) != 0) {
            VehicleFlareRenderer::Render(*mirror, 0, 0);
            if (Global<int>(NFS_AT(data_009017E4)) != 0) {
                WorldFlareRenderer::Render(*mirror, 0);
            }
        }
        EndShader(ShaderRegistry::Cell(17));
        BeginShader(ShaderRegistry::Cell(9));
        if (NFS_OBJ(bss_00982B48) != nullptr) {
            SetShaderInt(ShaderRegistry::Cell(9), 0x484u, 0xf);
            void* const texture =
                At<void*>(*Global<void**>(NFS_AT(bss_00982B48)), 0x18u);
            ScreenQuadRenderer::Render(texture, 0xffffffffu, 5u,
                                                    6u);
        }
        SetShaderInt(ShaderRegistry::Cell(9), 0x484u, 8);
        void** const overlay = Global<void**>(NFS_AT(bss_00982B4C));
        if (overlay != nullptr) {
            ScreenQuadRenderer::Render(At<void*>(*overlay, 0x18u),
                                                    0xffffffffu, 2u, 1u);
        }
        EndShader(ShaderRegistry::Cell(9));
        Global<void*>(NFS_LOCATION_ADDRESS(kCurrentShaderAddress)) = nullptr;
        SetShaderInt(ShaderRegistry::Cell(9), 0x484u, 0xf);
        RenderState::ApplyDefaults();
    }

    FlushDraws();
    ModelRenderer::ResetMaterialHistograms();
    NFS_OBJ(bss_00982B90) = 0u;
    NFS_OBJ(bss_00982B94) = 0u;
    NFS_OBJ(bss_00982B98) = 0u;

}

void SceneRenderer::RenderMainView(SceneCullingWorkspace& workspace, SceneView* view) {
    ::nfs::platform::render::native::SetPerfPass(Global<void*>(NFS_LOCATION_ADDRESS(kDeviceAddress)), ::nfs::platform::perf::Pass::Scene);
    void* const cull = &workspace.submissions;
    if (NFS_OBJ(bss_00919650, .field_08) != 0u &&
        At<int>(NFS_OBJ(bss_00919650, .field_60), 0x10u) != 0) {
        ::nfs::Named<PublishSkyState>(&::nfs::attrib::PublishBlendedSkyState_769580)(
            ::nfs::render::CurrentSkyLightingState(),
            At<float>(NFS_OBJ(bss_00919650, .field_68), 0x290u));
        ::nfs::Named<SampleRoad>(&::nfs::world::PublishRoadSample_753d90)(
            reinterpret_cast<void*>(NFS_AT(bss_009AE364)), view, nullptr);
        void* target = NFS_OBJ(bss_00919650, .field_60);
        BindRenderTarget(target);
        const bool visit = Global<int>(NFS_AT(data_009017C4)) != 0;
        NFS_OBJ(bss_00982A20) = target;
        Global<void*>(NFS_LOCATION_ADDRESS(kCurrentShaderAddress)) = nullptr;
        if (visit) {
            ::nfs::CodeAt<VisitCullObjects>(0x00724230u)(
                cull, reinterpret_cast<void*>(NFS_AT(bss_00919960)),
                CodeAddress<void*>(0x004faee0u));
        }
        if (Global<int>(NFS_AT(data_00901830)) > 0 &&
            PublishedRenderPass().effectLevel >= NFS_OBJ(data_008FAE50, .field_00)) {
            ::nfs::platform::render::native::SetPerfPass(Global<void*>(NFS_LOCATION_ADDRESS(kDeviceAddress)), ::nfs::platform::perf::Pass::Shadow);
            ShadowPassRenderer::Render(view, cull);
            ::nfs::platform::render::native::SetPerfPass(Global<void*>(NFS_LOCATION_ADDRESS(kDeviceAddress)), ::nfs::platform::perf::Pass::Scene);
        }
        target = NFS_OBJ(bss_00919650, .field_60);
        BindRenderTarget(target);
        NFS_OBJ(bss_00982A20) = target;
        Global<void*>(NFS_LOCATION_ADDRESS(kCurrentShaderAddress)) = nullptr;
        RenderState::ApplyDefaults();
        SetShaderInt(ShaderRegistry::Cell(19), 0x18cu, 7);
        ::nfs::render::SkyRenderer::DrawLayers(view,
            __builtin_bit_cast(float, Global<unsigned>(NFS_AT(data_008F92E4))), 0);
        ::nfs::world::SceneryRenderer::Render(
            *static_cast<::nfs::world::GrandSceneryCullInfo*>(cull), *view, 0x20u);
        FlushDraws();
        BeginShader(ShaderRegistry::Cell(0));
        ::nfs::render::WorldSceneRenderer::RenderModels(view, 0);
        EndShader(ShaderRegistry::Cell(0));
        Global<void*>(NFS_LOCATION_ADDRESS(kCurrentShaderAddress)) = nullptr;
        FlushDraws();
        BeginShader(ShaderRegistry::Cell(17));
        ::nfs::world::SkidClan::DrawVisible(view);
        EndShader(ShaderRegistry::Cell(17));
        BeginShader(ShaderRegistry::Cell(17));
        ::nfs::world::NotifyRenderViewListeners(view, 0);
        EndShader(ShaderRegistry::Cell(17));
        Global<void*>(NFS_LOCATION_ADDRESS(kCurrentShaderAddress)) = nullptr;
        FlushDraws();
        BeginShader(ShaderRegistry::Cell(17));
        ::nfs::CodeAt<VoidFunction>(0x00667660u)();
        EndShader(ShaderRegistry::Cell(17));
        Global<void*>(NFS_LOCATION_ADDRESS(kCurrentShaderAddress)) = nullptr;
        FlushDraws();
        if (Global<int>(NFS_AT(publishedGameFlow, __builtin_offsetof(::nfs::game::GameFlowManager, state))) == 3) {
            BeginShader(ShaderRegistry::Cell(17));
            ::nfs::render::FrontendSceneRenderer::RenderCars(view,
                                              reinterpret_cast<void*>(1u));
            EndShader(ShaderRegistry::Cell(17));
            Global<void*>(NFS_LOCATION_ADDRESS(kCurrentShaderAddress)) = nullptr;
            FlushDraws();
            void* const garage = CodeAt<FindGarage>(0x007a1fa0u)();
            if (garage != nullptr) {
                ::nfs::Named<RenderGarage>(&::nfs::frontend::Spawn_7a2200)(garage, 1u);
            }
            FlushDraws();
            BeginShader(ShaderRegistry::Cell(17));
            ::nfs::render::FrontendSceneRenderer::RenderCars(view, nullptr);
            EndShader(ShaderRegistry::Cell(17));
            Global<void*>(NFS_LOCATION_ADDRESS(kCurrentShaderAddress)) = nullptr;
            FlushDraws();
        }
        void* const hud = NFS_OBJ(bss_00919650, .field_64);
        if (Global<int>(NFS_AT(publishedGameFlow, __builtin_offsetof(::nfs::game::GameFlowManager, state))) == 6 && At<int>(hud, 0x30u) != 0) {
            // Four corners of 0x10 bytes (x, y, z from the four points at
            // +0x14C of the HUD object, three words apart, the last two
            // swapped: corner 2 takes +0x170, corner 3 +0x164), texture
            // pairs at +0x40, four colours at +0x80 that end all 0xFF, and
            // a nought byte at +0x90. The fourth word of each corner is left
            // as the frame had it.
            unsigned char quad[0x94];
            constexpr unsigned kSource[4] = {0x14cu, 0x158u, 0x170u, 0x164u};
            for (unsigned corner = 0; corner < 4u; ++corner) {
                for (unsigned axis = 0; axis < 3u; ++axis) {
                    At<unsigned>(quad, corner * 0x10u + axis * 4u) =
                        At<unsigned>(hud, kSource[corner] + axis * 4u);
                }
            }
            At<unsigned>(quad, 0x40u) = 0x00000000u;
            At<unsigned>(quad, 0x44u) = 0x00000000u;
            At<unsigned>(quad, 0x48u) = 0x3f800000u;
            At<unsigned>(quad, 0x4cu) = 0x00000000u;
            At<unsigned>(quad, 0x50u) = 0x3f800000u;
            At<unsigned>(quad, 0x54u) = 0x3f800000u;
            At<unsigned>(quad, 0x58u) = 0x00000000u;
            At<unsigned>(quad, 0x5cu) = 0x3f800000u;
            At<unsigned char>(quad, 0x90u) = 0u;
            At<unsigned>(quad, 0x80u) = 0xffffffffu;
            At<unsigned>(quad, 0x84u) = 0xffffffffu;
            At<unsigned>(quad, 0x88u) = 0xffffffffu;
            At<unsigned>(quad, 0x8cu) = 0xffffffffu;
            BeginShader(ShaderRegistry::Cell(7));
            ::nfs::CodeAt<RenderQuad>(0x006d1a40u)(
                quad, nullptr, DefaultWorldTransform(), nullptr);
            EndShader(ShaderRegistry::Cell(7));
            Global<void*>(NFS_LOCATION_ADDRESS(kCurrentShaderAddress)) = nullptr;
        }
        if (::nfs::MotionBlurEnabled() && Global<int>(NFS_AT(data_009017DC)) != 0 && Global<int>(NFS_AT(data_008F9218)) != 0) {
            MotionBlurRenderer::Render();
        }
        RenderState::ApplyDefaults();
        ::nfs::Named<RenderView>(&::nfs::ai::Publish_41ad20)(view);
        BeginShader(ShaderRegistry::Cell(17));
        ::nfs::CodeAt<VoidFunction>(0x00667660u)();
        EndShader(ShaderRegistry::Cell(17));
        Global<void*>(NFS_LOCATION_ADDRESS(kCurrentShaderAddress)) = nullptr;
        FlushDraws();
        BeginShader(ShaderRegistry::Cell(8));
        EndShader(ShaderRegistry::Cell(8));
        const bool flares = Global<int>(NFS_AT(data_009017E4)) != 0;
        Global<void*>(NFS_LOCATION_ADDRESS(kCurrentShaderAddress)) = nullptr;
        if (flares) {
            if (Global<int>(NFS_AT(data_009017E0)) != 0) {
                SetPipelineProperty(::nfs::platform::render::gpu::PipelineProperty::DepthWrite, 0u);
                FlarePassRenderer::Render();
                SetPipelineProperty(::nfs::platform::render::gpu::PipelineProperty::DepthWrite, 1u);
            } else {
                BeginShader(ShaderRegistry::Cell(17));
                SetPipelineProperty(::nfs::platform::render::gpu::PipelineProperty::DepthWrite, 0u);
                WorldFlareRenderer::Render(*view, 0);
                VehicleFlareRenderer::Render(*view, 0, 0);
                PooledFlareRenderer::Render(*reinterpret_cast<SceneView*>(view));
                SetPipelineProperty(::nfs::platform::render::gpu::PipelineProperty::DepthWrite, 1u);
                EndShader(ShaderRegistry::Cell(17));
                Global<void*>(NFS_LOCATION_ADDRESS(kCurrentShaderAddress)) = nullptr;
            }
        }
        if (Global<int>(NFS_AT(data_009017D0)) != 0) {
            BeginShader(ShaderRegistry::Cell(0));
            ::nfs::CodeAt<RenderViewStage>(0x0044b190u)(view, 0);
            EndShader(ShaderRegistry::Cell(0));
            Global<void*>(NFS_LOCATION_ADDRESS(kCurrentShaderAddress)) = nullptr;
        }
        SetShaderInt(ShaderRegistry::Cell(19), 0x18cu, 8);
        ::nfs::render::frame_render_flags::SkyLayerUsesSinglePass() = 1u;
        SetPipelineProperty(::nfs::platform::render::gpu::PipelineProperty::DepthCompare, static_cast<unsigned>(::nfs::platform::render::gpu::Compare::LessEqual));
        ::nfs::render::SkyRenderer::DrawLayers(view,
            __builtin_bit_cast(float, Global<unsigned>(NFS_AT(data_008F92E4))), 0);
        ::nfs::render::frame_render_flags::SkyLayerUsesSinglePass() = 0u;
        SetShaderInt(ShaderRegistry::Cell(19), 0x18cu, 7);
        if (Global<int>(NFS_AT(data_009017EC)) != 0) {
            BeginShader(ShaderRegistry::Cell(18));
            ParticleRenderer::Render(EmitterSystem::Current(), view);
            EndShader(ShaderRegistry::Cell(18));
            Global<void*>(NFS_LOCATION_ADDRESS(kCurrentShaderAddress)) = nullptr;
        }
        if (Global<int>(NFS_AT(publishedGameFlow, __builtin_offsetof(::nfs::game::GameFlowManager, state))) == 6 && Global<int>(NFS_AT(data_009017EC)) != 0) {
            BeginShader(ShaderRegistry::Cell(18));
            SetPipelineProperty(::nfs::platform::render::gpu::PipelineProperty::DepthWrite, 0u);
            ::nfs::Named<ObjectUpdate>(&::nfs::world::StepLevels_758100)(NFS_OBJ(bss_00919650, .field_68));
            SetPipelineProperty(::nfs::platform::render::gpu::PipelineProperty::DepthWrite, 1u);
            EndShader(ShaderRegistry::Cell(18));
            Global<void*>(NFS_LOCATION_ADDRESS(kCurrentShaderAddress)) = nullptr;
        }
        SunFlareRenderer::Render(
            &SceneOcclusionProbe::Global(), *view);
        VisualTreatment* const treatment = VisualTreatment::Publication();
        if (treatment != nullptr) {
            ::nfs::Named<RenderObject>(&::nfs::world::IVisualTreatment_Update)(treatment, view);
        }
    }

}

void SceneRenderer::ComposeFrame(SceneView* view) {
    ::nfs::platform::render::native::SetPerfPass(Global<void*>(NFS_LOCATION_ADDRESS(kDeviceAddress)), ::nfs::platform::perf::Pass::Postprocess);
    // 0x006DF59E.
    const unsigned char tint = ::nfs::render::frame_render_flags::FrameTintPending();
    ++Global<int>(NFS_AT(bss_009885B8));
    Global<unsigned char>(NFS_AT(bss_00982B8C)) = 0u;
    if (tint != 0u) {
        SetPipelineProperty(::nfs::platform::render::gpu::PipelineProperty::ColourMask, 7u);
        TintedSurfaceRenderer::Render(NFS_OBJ(bss_00982A28), 0u,
                                            0xffffffffu, 1u, 7u, 1u, 0u);
    }

    const unsigned char blur = Global<int>(NFS_AT(data_009017FC)) != 0 ? 1u : 0u;
    const int mode = Global<int>(NFS_AT(publishedGameFlow, __builtin_offsetof(::nfs::game::GameFlowManager, state)));
    NFS_OBJ(bss_00982B26) = blur;
    Global<unsigned char>(NFS_AT(bss_00982B27)) =
        (mode == 6 && Global<int>(NFS_AT(data_0090180C)) != 0) ? 1u : 0u;
    void* const hud = NFS_OBJ(bss_00919650, .field_64);
    NFS_OBJ(bss_00982B29) =
        (At<int>(hud, 0xcu) != 0 && Global<int>(NFS_AT(data_00901804)) != 0) ? 1u : 0u;
    const unsigned char rain =
        (mode == 6 && Global<int>(NFS_AT(data_00901810)) != 0 &&
         Global<int>(NFS_AT(data_009017EC)) != 0)
            ? 1u
            : 0u;
    const int models = Global<int>(NFS_AT(data_009017D0));
    Global<unsigned char>(NFS_AT(bss_00982B2A)) = rain;
    const bool point =
        models != 0 && Global<unsigned char>(NFS_AT(nisPixelationEnableStorage)) != 0u;
    if (blur != 0u || rain != 0u || Global<int>(NFS_AT(data_00901828)) != 0 ||
        models != 0) {
        SurfaceFilterPasses::ResolveScene();
        if (Global<int>(NFS_AT(data_00901828)) != 0) {
            SurfaceFilterPasses::FilterRepeatedly();
        }
    }

    unsigned char composite = 0u;
    unsigned char grade = 0u;
    unsigned char raindrops = 0u;
    unsigned char blended = 0u;
    unsigned char rectangle = 0u;
    if (NFS_OBJ(bss_00982B26) != 0u) {
        composite = 1u;
    } else if (Global<int>(NFS_AT(data_00901800)) != 0) {
        grade = 1u;
    } else if (Global<int>(NFS_AT(data_00901828)) != 0) {
        blended = 1u;
    } else if (NFS_OBJ(bss_00982B24) == 0u) {
        if (point) {
            rectangle = 1u;
        } else {
            raindrops = 1u;
        }
    }

    // [esp+0x14]: every write the original makes to it is a store.
    volatile float strength = 0.0f;
    if (Global<unsigned char>(NFS_AT(bss_00982B30)) != 0u) {
        strength = Global<float>(NFS_AT(bss_00982B2C));
    } else {
        const bool game = Global<int>(NFS_AT(publishedGameFlow, __builtin_offsetof(::nfs::game::GameFlowManager, state))) == 6;
        void* const settings = ShaderRegistry::Read(13);
        bool scale = true;
        if (!game) {
            NFS_OBJ(data_008F94C0) = 0.5f;
            NFS_OBJ(data_008F94C4) = 0.5f;
            NFS_OBJ(data_008F94EC) = 0.2f;
            NFS_OBJ(data_008F94C8, .field_00) = 0.5f;
            strength = 0.8f;
            if (At<unsigned>(settings, 0xcu) == 0u) {
                scale = false;
            } else {
                strength = 0.4f;
                NFS_OBJ(data_008F94EC) = 0.14f;
            }
        } else if (At<int>(hud, 0x24u) != 0) {
            NFS_OBJ(data_008F94EC) = 0.0f;
            strength = At<float>(hud, 0xf0u);
            NFS_OBJ(data_008F94C0) = At<float>(hud, 0xe0u);
            NFS_OBJ(data_008F94C4) = At<float>(hud, 0xe4u);
            NFS_OBJ(data_008F94C8, .field_00) = At<float>(hud, 0xe8u);
            NFS_OBJ(data_008F94C0) =
                NFS_OBJ(data_008F94C0) * NFS_OBJ(sharedUnsignedByteNormalizationScale);
            NFS_OBJ(data_008F94C4) =
                NFS_OBJ(data_008F94C4) * NFS_OBJ(sharedUnsignedByteNormalizationScale);
            NFS_OBJ(data_008F94C8, .field_00) =
                NFS_OBJ(data_008F94C8, .field_00) * NFS_OBJ(sharedUnsignedByteNormalizationScale);
        }
        if (scale && At<unsigned>(settings, 0xcu) != 0u) {
            strength = strength * NFS_OBJ(sharedGeneralHalf);
            NFS_OBJ(data_008F94EC) =
                NFS_OBJ(data_008F94EC) * NFS_OBJ(sharedFloat0p7);
        }
    }

    if (Global<unsigned char>(NFS_AT(bss_00982B2A)) != 0u) {
        RainDropRenderer::Render(raindrops);
    }
    if (point) {
        ::nfs::Named<ObjectUpdate>(&::nfs::world::UpdateScreenPoint_73d0c0)(NFS_OBJ(bss_00919650, .field_6C));
        RectangleBlurRenderer::Render(view, rectangle);
    }
    if (Global<int>(NFS_AT(data_00901800)) != 0) {
        const float low = NFS_OBJ(data_008F94E4);
        volatile float blend = static_cast<float>(
            (Wide(NFS_OBJ(data_008F94E8)) - low) * strength + low);
        ColourGradingRenderer::Render(blend, grade);
    }
    RenderState::ClearTextures();
    if (Global<int>(NFS_AT(data_00901828)) != 0) {
        VisualTreatment* const pass = VisualTreatment::Publication();
        if (pass != nullptr && ColourTreatmentRenderer::Enabled()) {
            BlendedPassRenderer::Render(pass, blended);
        }
    }
    if (NFS_OBJ(bss_00982B26) != 0u) {
        RenderState::ClearTextures();
        FrameCompositor::Render(composite);
        RenderState::ClearTextures();
    }
}

void SceneRenderer::RenderFrame() {
    SceneCullingWorkspace workspace;
    PrepareFrame(workspace);
    // The original aborts the entire frame when the requested reflection
    // target is unavailable; it does not continue with the main view.
    ::nfs::platform::render::native::SetPerfPass(Global<void*>(NFS_LOCATION_ADDRESS(kDeviceAddress)), ::nfs::platform::perf::Pass::Reflection);
    if (!RenderPlanarReflection(workspace)) return;
    RenderEnvironmentViews(workspace);
    RenderRearView(workspace);
    auto* const view = reinterpret_cast<SceneView*>(NFS_LOCATION_ADDRESS(kMainViewAddress));
    void* const device=NFS_OBJ(bss_00982BDC,.field_00);
    auto* const mainBinding=static_cast<SurfaceBinding*>(NFS_OBJ(bss_00919650,.field_60));
    // Main-scene bank initialization owns the following copies and draw.
    ::nfs::platform::render::native::SetPerfPass(device, ::nfs::platform::perf::Pass::Scene);
    const bool xboxBank=NFS_OBJ(bss_00919650,.field_08)!=0 && mainBinding && mainBinding->unk_10!=0 &&
        xbox360::BeginMainScene(device,*mainBinding,VisualTreatment::Publication());
    if(NFS_OBJ(bss_00919650,.field_08)!=0 && mainBinding && mainBinding->unk_10!=0 &&
       xbox360_environment::ActiveGraphicsProfile()==GraphicsProfile::Xbox360 && !xboxBank) return;
    if (!xboxBank) {
        RenderMainView(workspace, view);
        ComposeFrame(view);
        return;
    }
    struct MainPass {
        SceneCullingWorkspace& workspace;
        SceneView* view;
        void* device;
    } pass{workspace,view,device};
    // C++ destructors alone do not participate in the game's native x86 EH.
    // Include the final copies in this scope so their failure also restores
    // every temporarily published scene/postprocess target.
    platform::RunWithRuntimeCleanup([](void* payload) {
        auto& pass=*static_cast<MainPass*>(payload);
        RenderMainView(pass.workspace,pass.view);
        ComposeFrame(pass.view);
        xbox360::EndMainScene(pass.device);
    },[](void* payload) {
        xbox360::RestoreMainScene(static_cast<MainPass*>(payload)->device);
    },&pass);
}

}  // namespace nfs::render

namespace nfs::world {
void Render_6de300() { render::SceneRenderer::RenderFrame(); }
}  // namespace nfs::world

NFS_BIND_CODE(0x006de300, nfs::world::Render_6de300);
NFS_DIAGNOSTIC_CODE(0x006de300, nfs::world::Render_6de300);
