#include "game/render/passes/xbox360_rearview_quad.h"
#include "platform/render_gpu.h"
#include "platform/render/materials.h"
#include "game/video/playback/movie_playback_state.h"
#include "game/render/textures/surface_binding.h"
#include "game/render/textures/cube_map_targets.h"
#include "game/render/textures/profile_textures.h"
#include "game/render/scene/scene_view.h"
#include "game/render/shaders/shader_registry.h"
#include "game/render/shaders/shader_types.h"
#include "game/render/shaders/xbox360_parameters.h"
#include "game/render/profiles/graphics_profile_runtime.h"
#include "game/render/lighting/xbox360_environment.h"
#include "game/render/scene/frame_matrices.h"
#include "game/render/device/render_state.h"
#include "game/render/shaders/alpha_state.h"
#include "game/render/passes/frontend_quad_renderer.h"
#include "game/render/scene/frontend_renderer.h"
#include "game/render/passes/effect_draw_queue.h"
#include "game/frontend/widescreen.h"
#include "platform/render.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void Sync_516f70();
}  // namespace nfs::frontend
namespace nfs::render {
void* GetTextureInfo_503400(unsigned, int, int);
void* NFS_STDCALL MatrixMultiply_7e7d5e(void* out, const void* first, const void* second);
void* NFS_THISCALL Reset_6c0a30(void* self);
}  // namespace nfs::render
namespace nfs::str { unsigned Hash(const char* text); }

namespace nfs::render {
struct FrontendRenderWorkspace {
    alignas(16) unsigned char fill[0x40];
    alignas(16) unsigned identity[16];
};

namespace {

template <class T>
inline volatile T& At(void* base, unsigned offset) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
inline volatile T& Global(unsigned address) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(address);
}

inline void* Bytes(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

// The ordinary virtual: the object travels in ecx.
using VirtualVoidFn = void NFS_THISCALL(void* self);

template <class Fn>
inline Fn* Slot(void* object, unsigned offset) {
    return reinterpret_cast<Fn*>(
        *reinterpret_cast<void**>(*reinterpret_cast<unsigned char**>(object) +
                                  offset));
}

// Existing matrix implementation retains the original three-pointer contract.
using MatrixMultiplyFn = void* NFS_STDCALL(void* out, const void* first,
                                           const void* second);

// All four end on a bare `ret`, so all four are cdecl.

using MixFn = unsigned(unsigned first, unsigned second);
using OwnerFn = void*();
using ResetQuadFn = void* NFS_THISCALL(void* self);
using SyncFn = void();

constexpr auto kDevice = NFS_DATA_LOCATION(bss_00982BDC);
constexpr auto kRenderer = NFS_DATA_LOCATION(bss_00982C80);
constexpr auto kFrameOwner = NFS_DATA_LOCATION(bss_00982A20);
constexpr unsigned kWorldSceneSlot = 9;
constexpr unsigned kOverlaySceneSlot = 10;
constexpr auto kOverlayGate = NFS_DATA_LOCATION(data_00901794);
constexpr auto kOverlayTexture = NFS_DATA_LOCATION(bss_00982A7C);

constexpr unsigned kOne = 0x3f800000u;

void SetPipelineProperty(::nfs::platform::render::gpu::PipelineProperty state, unsigned value) {
    void* const device = Global<void*>(NFS_LOCATION_ADDRESS(kDevice));
    ::nfs::platform::render::SetPipelineProperty(device, state, value);
}

void SetSamplerProperty(unsigned sampler, ::nfs::platform::render::gpu::SamplerProperty state, unsigned value) {
    void* const device = Global<void*>(NFS_LOCATION_ADDRESS(kDevice));
    ::nfs::platform::render::SetSamplerProperty(device, sampler, state, value);
}

void SetVertexDeclaration(void* declaration) {
    void* const device = Global<void*>(NFS_LOCATION_ADDRESS(kDevice));
    ::nfs::platform::render::SetVertexDeclaration(device, declaration);
}

void MakeIdentity(unsigned* words) {
    words[0x0] = kOne;
    words[0x1] = 0u;
    words[0x2] = 0u;
    words[0x3] = 0u;
    words[0x4] = 0u;
    words[0x5] = kOne;
    words[0x6] = 0u;
    words[0x7] = 0u;
    words[0x8] = 0u;
    words[0x9] = 0u;
    words[0xa] = kOne;
    words[0xb] = 0u;
    words[0xc] = 0u;
    words[0xd] = 0u;
    words[0xe] = 0u;
    words[0xf] = kOne;
}

// Everything one scene does between the renderer taking it and giving it back.
void OpenScene(void* renderer, void* fill) {
    Global<void*>(NFS_LOCATION_ADDRESS(kRenderer)) = renderer;
    Slot<VirtualVoidFn>(renderer, 0x4u)(renderer);
    SetVertexDeclaration(At<void*>(renderer, 0x4cu));

    void* const scene = At<void*>(renderer, 0x48u);
    ::nfs::render::BeginMaterialWithXbox360Parameters(static_cast<::nfs::platform::render::Material*>(scene),static_cast<unsigned*>(fill), 0u);
}

void CloseScene(void* renderer) {
    Slot<VirtualVoidFn>(renderer, 0x8u)(renderer);

    void* const scene = At<void*>(renderer, 0x48u);
    ::nfs::platform::render::EndMaterial(static_cast<::nfs::platform::render::Material*>(scene));
}

// WidescreenFix's two FE transform hooks, at 0x006E6FB7/0x006E7011.
void PublishFrontEndMatrices(const void* matrix) {
    void* const device=Global<void*>(NFS_LOCATION_ADDRESS(kDevice));
    if (PublishXbox360FrontendParameters(device)!=0)
        profiles::FailGraphicsProfileRuntime(device,"frontend source parameter setup failed");
    alignas(16) float scaled[16];
    __builtin_memcpy(scaled, matrix, sizeof(scaled));
    const bool playingMovie = *reinterpret_cast<::nfs::video::MoviePlayer* const*>(NFS_ADDR(::nfs::video::MoviePlayback().player)) != nullptr;
    if (!playingMovie && xbox360_environment::ActiveGraphicsProfile() == GraphicsProfile::Xbox360) {
        // FEScalingMode=1, ASI 0x1002EEC5..EFB6. BuildVertex already supplies
        // the 4:3/aspect horizontal correction, so apply only its relative scale.
        const bool wide = ::nfs::frontend::widescreen::Aspect() >= 16.0f / 9.0f;
        scaled[0] *= wide ? 0.92f : 0.9f;
        scaled[5] *= wide ? 0.92f : 14.0f / 15.0f;
    } else {
        const float scale = playingMovie ? ::nfs::frontend::widescreen::MovieScale()
                                        : ::nfs::frontend::widescreen::FrontEndScale();
        scaled[0] *= scale;
        scaled[5] *= scale;
    }
    FrameMatrices::Publish(scaled, 0);
}

bool DrawXbox360CubeMirror() {
    using namespace ::nfs::platform::render;
    void* const device = Global<void*>(NFS_LOCATION_ADDRESS(kDevice));
    auto* const shader = static_cast<ShaderBase*>(ShaderRegistry::ReadVolatile(4));
    if (!shader || SurfaceBindings::Backbuffer().width <= 0 ||
        SurfaceBindings::Backbuffer().height <= 0) return false;
    auto* const material = static_cast<Material*>(At<void*>(shader, 0x48u));
    const unsigned key = ::nfs::str::Hash("RVM_MASK");
    void* record = GetTextureInfo_503400(key, 0, 0);
    record = ResolveProfileTexture(key, record);
    void* const platform = record ? At<void*>(record, 0) : nullptr;
    void* const mask = platform ? At<void*>(platform, 0x18u) : nullptr;
    auto* const diffuse = FindMaterialParameter(material, "diffusemap");
    auto* const environment = FindMaterialParameter(material, "EnvMapTex");
    if (!mask || !CubeMapTargets::Slots().renderTexture || !diffuse || !environment ||
        SelectPreparedProfileTechnique(material, "rvm") < 0) return false;

    const auto& target=SurfaceBindings::Backbuffer();
    const auto quad=BuildXboxRearViewQuad(static_cast<float>(target.width),static_cast<float>(target.height),
        ::nfs::frontend::widescreen::Aspect()>=16.f/9.f);
    Global<void*>(NFS_LOCATION_ADDRESS(kRenderer)) = shader;
    SetSurfaceVertexLayout(device, SurfaceVertexLayout::PositionNormalColourUv2);
    unsigned passes = 0;
    // The common inline-begin wrapper selects the ordinary/depth phase;
    // preserve the explicitly selected rvm phase while publishing its inputs.
    const bool begun = PublishXbox360Parameters(*shader, device) == 0 &&
        BeginMaterial(material, &passes, 0) >= 0;
    bool success = begun && MaterialSetTexture(material, diffuse, mask) >= 0 &&
        MaterialSetTexture(material, environment, CubeMapTargets::Slots().renderTexture) >= 0;
    const bool passBegun = success && passes != 0 && BeginMaterialPass(material, 0) >= 0;
    // BeginMaterialPass already applied the unchanged RVM pass.
    success = passBegun &&
        SubmitVertices(device, gpu::Primitive::TriangleStrip, 4, quad.data(), sizeof(XboxRearViewVertex)) >= 0;
    if (passBegun) EndMaterialPass(material);
    if (begun) EndMaterial(material);
    if (SelectPreparedProfileTechnique(material, nullptr) < 0) success = false;
    return success;
}

}  // namespace

void FrontendRenderer::ConfigureTarget() {
    RenderState::ApplyDefaults();
    ::nfs::render::EffectDrawQueue::SortAndFlush();

    {
        void* const device = Global<void*>(NFS_LOCATION_ADDRESS(kDevice));
        // SetRenderTarget(index, surface): `push edx; push esi(0); push eax`
        // at 0x006E6E66 -- target 0 first, the surface second.
        ::nfs::platform::render::SetRenderTarget(
            device, 0u, SurfaceBindings::ReadBackbuffer().colour);
    }
    {
        void* const device = Global<void*>(NFS_LOCATION_ADDRESS(kDevice));
        ::nfs::platform::render::SetDepthSurface(device,
                                                  SurfaceBindings::ReadBackbuffer().depth);
    }

    ::nfs::platform::render::gpu::Viewport viewport;
    viewport.width = static_cast<unsigned>(SurfaceBindings::ReadBackbuffer().width);
    viewport.height = static_cast<unsigned>(SurfaceBindings::ReadBackbuffer().height);
    viewport.x = 0u;
    viewport.y = 0u;
    viewport.nearDepth = 0.0f;
    viewport.farDepth = 1.0f;
    {
        void* const device = Global<void*>(NFS_LOCATION_ADDRESS(kDevice));
        ::nfs::platform::render::SetViewport(device, viewport);
    }

}

void* FrontendRenderer::RenderLayers(FrontendRenderWorkspace& workspace) {
    void* const world = ShaderRegistry::ReadVolatile(kWorldSceneSlot);

    Global<void*>(NFS_LOCATION_ADDRESS(kFrameOwner)) = &SurfaceBindings::Backbuffer();
    Global<void*>(NFS_LOCATION_ADDRESS(kRenderer)) = nullptr;

    {
        void* const scene = At<void*>(world, 0x48u);
        void* const handle = At<void*>(At<void*>(world, 0x44u), 0x484u);
        ::nfs::platform::render::MaterialSetInt(static_cast<::nfs::platform::render::Material*>(scene),static_cast<::nfs::platform::render::MaterialParameter*>(handle), 0xfu);
    }

    OpenScene(world, workspace.fill);
    MakeIdentity(workspace.identity);

    {
        void* const matrices = SceneViewRegistry::Data()[0].platform;
        ::nfs::CopyWords(matrices, workspace.identity, 0x10u);
        ::nfs::Named<MatrixMultiplyFn>(&::nfs::render::MatrixMultiply_7e7d5e)(
            Bytes(matrices, 0x80u), matrices, Bytes(matrices, 0x40u));
    }
    {
        void* const matrices = SceneViewRegistry::Data()[0].platform;
        ::nfs::CopyWords(Bytes(matrices, 0x40u), workspace.identity, 0x10u);
        ::nfs::Named<MatrixMultiplyFn>(&::nfs::render::MatrixMultiply_7e7d5e)(
            Bytes(matrices, 0x80u), matrices, Bytes(matrices, 0x40u));
    }

    PublishFrontEndMatrices(workspace.identity);

    CloseScene(world);

    void* const overlay = ShaderRegistry::ReadVolatile(kOverlaySceneSlot);
    OpenScene(overlay, workspace.fill);
    PublishFrontEndMatrices(workspace.identity);
    CloseScene(overlay);

    OpenScene(world, workspace.fill);

    SetPipelineProperty(::nfs::platform::render::gpu::PipelineProperty::DepthWrite, 0u);
    SetPipelineProperty(::nfs::platform::render::gpu::PipelineProperty::DepthTest, 0u);
    return world;
}

void FrontendRenderer::DrawOverlay(void* world) {
    const unsigned gate = Global<unsigned>(NFS_LOCATION_ADDRESS(kOverlayGate));
    const unsigned mixed =
        ::nfs::CodeAt<MixFn>(0x006e6380u)(gate, gate);

    if (static_cast<unsigned short>(mixed) == 0x188u) {
        if (xbox360_environment::ActiveGraphicsProfile() != GraphicsProfile::Xbox360 &&
            SceneViewRegistry::Rear().enabled != 0) {
            alignas(16) unsigned char quad[0x94];
            ::nfs::Named<ResetQuadFn>(&::nfs::render::Reset_6c0a30)(quad);

            At<float>(quad, 0x00u) = ::nfs::frontend::widescreen::HudOffset() + 450.0f;
            At<float>(quad, 0x04u) = 19.0f;
            At<float>(quad, 0x10u) = ::nfs::frontend::widescreen::HudOffset() + 190.0f;
            At<float>(quad, 0x14u) = 19.0f;
            At<float>(quad, 0x20u) = ::nfs::frontend::widescreen::HudOffset() + 190.0f;
            At<float>(quad, 0x24u) = 89.0f;
            At<float>(quad, 0x30u) = ::nfs::frontend::widescreen::HudOffset() + 450.0f;
            At<float>(quad, 0x34u) = 89.0f;

            At<unsigned>(quad, 0x80u) = 0xffffffffu;
            At<unsigned>(quad, 0x84u) = 0xffffffffu;
            At<unsigned>(quad, 0x88u) = 0xffffffffu;
            At<unsigned>(quad, 0x8cu) = 0xffffffffu;

            {
                void* const scene = At<void*>(world, 0x48u);
                void* const handle =
                    At<void*>(At<void*>(world, 0x44u), 0x22cu);
                ::nfs::platform::render::MaterialSetTexture(static_cast<::nfs::platform::render::Material*>(scene),static_cast<::nfs::platform::render::MaterialParameter*>(handle), Global<void*>(NFS_LOCATION_ADDRESS(kOverlayTexture)));

            SetSamplerProperty(0u, ::nfs::platform::render::gpu::SamplerProperty::AddressU, static_cast<unsigned>(::nfs::platform::render::gpu::AddressMode::Clamp));
            SetSamplerProperty(0u, ::nfs::platform::render::gpu::SamplerProperty::AddressV, static_cast<unsigned>(::nfs::platform::render::gpu::AddressMode::Clamp));

            ::nfs::render::AlphaState::SetTest(0u, 1u);
            ::nfs::render::AlphaState::SetBlend(1u, 5u, 6u);
            ::nfs::render::AlphaState::Commit();
            ::nfs::render::FrontendQuadRenderer::Render(quad, nullptr, 0);

            SetSamplerProperty(0u, ::nfs::platform::render::gpu::SamplerProperty::AddressU, static_cast<unsigned>(::nfs::platform::render::gpu::AddressMode::Repeat));
            SetSamplerProperty(0u, ::nfs::platform::render::gpu::SamplerProperty::AddressV, static_cast<unsigned>(::nfs::platform::render::gpu::AddressMode::Repeat));
            }
        }

        ::nfs::CodeAt<OwnerFn>(0x00516e10u)();
        ::nfs::Named<SyncFn>(&::nfs::frontend::Sync_516f70)();
    }
}

void FrontendRenderer::RenderArguments(const volatile unsigned& withoutOverlay) {
    ConfigureTarget();
    // The source draws after postprocessing and before the frontend, gated by
    // the camera mode rather than the separate PC mirror's enabled byte.
    if (xbox360_environment::ActiveGraphicsProfile() == GraphicsProfile::Xbox360 &&
        Global<unsigned>(NFS_AT(bss_00982B3C)) == 2u) {
        SetPipelineProperty(::nfs::platform::render::gpu::PipelineProperty::DepthTest, 0u);
        SetPipelineProperty(::nfs::platform::render::gpu::PipelineProperty::DepthWrite, 0u);
        if (!DrawXbox360CubeMirror()) {
            profiles::FailGraphicsProfileRuntime(
                Global<void*>(NFS_LOCATION_ADDRESS(kDevice)), "cubemap rear-view mirror draw failed");
        }
        Global<void*>(NFS_LOCATION_ADDRESS(kRenderer)) = nullptr;
        SetPipelineProperty(::nfs::platform::render::gpu::PipelineProperty::DepthTest, 1u);
        SetPipelineProperty(::nfs::platform::render::gpu::PipelineProperty::DepthWrite, 1u);
    }
    FrontendRenderWorkspace workspace;
    void* const world = RenderLayers(workspace);
    if (withoutOverlay == 0) DrawOverlay(world);

    CloseScene(world);

    Global<void*>(NFS_LOCATION_ADDRESS(kRenderer)) = nullptr;
    SetPipelineProperty(::nfs::platform::render::gpu::PipelineProperty::DepthTest, 1u);
    SetPipelineProperty(::nfs::platform::render::gpu::PipelineProperty::DepthWrite, 1u);
}

void FrontendRenderer::Render(bool withOverlay) {
    const volatile unsigned withoutOverlay = withOverlay ? 0u : 1u;
    RenderArguments(withoutOverlay);
}

struct FrontendRendererEntries {
    __attribute__((used, noinline)) static void Render(const volatile unsigned& withoutOverlay) {
        FrontendRenderer::RenderArguments(withoutOverlay);
    }
};

// 0x006E6E40 reads its caller's word after drawing the layers; borrow that cell.
__attribute__((naked, noinline)) void DrawFrontEndFrame_6e6e40(
        [[maybe_unused]] unsigned withoutOverlay) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tcall %P0\n\t"
                 "lea 4(%%esp),%%esp\n\tret"
                 :: "i"(&FrontendRendererEntries::Render));
}

}  // namespace nfs::render

NFS_BIND_CODE(0x006e6e40, nfs::render::DrawFrontEndFrame_6e6e40);
NFS_DIAGNOSTIC_CODE(0x006e6e40, nfs::render::DrawFrontEndFrame_6e6e40);
