#if defined(__x86_64__)
#include "game/render/scene/projection_preparation.h"
#include "game/render/scene/aimed_scene_camera.h"
#include "game/render/scene/scene_view.h"
#include <bit>
namespace nfs::render {
void PrepareViewProjections(ProjectionPreparation& frame) {
    auto& environment = frame.environment;
    if (environment.enabled != 0)
        PlaceEnvironmentMapCameras(environment.focus, environment.eyeOffset, environment.context);
    for (unsigned index = 0; index < SceneViewRegistry::Count; ++index) {
        auto& view = frame.views[index];
        auto* const projection = static_cast<ViewProjectionPrefix*>(view.platform);
        if (index == 8)
            AimedSceneCamera::Update(view, 0, frame.aimed, frame.targetScratch);
        if (view.enabled != 0 || index >= 18) {
            const unsigned nearWord = view.index == 3 ? static_cast<unsigned>(frame.rearNearWord) : 0;
            const ProjectionConfiguration configuration{std::bit_cast<float>(nearWord), 15000.f, true};
            ViewProjection::Configure(*projection, view, configuration, frame.environments[index]);
        }
    }
}
} // namespace nfs::render
#else
#include "platform/render/materials.h"
#include "platform/render/native.h"
#include "game/render/particles/xbox360_particles.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/render/original_data/screenshot_request_slot.h"
#include "game/render/scene/default_alpha_material.h"
#include "game/video/playback/movie_playback_state.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/render/scene/frame_counters.h"
#include "game/render/scene/render_frame_stamp.h"
#include "game/render/postprocess/visual_treatment.h"
#include "game/render/device/render_pass_publication.h"
#include "game/render/lighting/sky_lighting_state.h"
#include "game/render/scene/frame_render_flags.h"
#include "game/runtime/process_state.h"
#include "game/render/shaders/shader_techniques.h"
#include "game/render/shaders/shader_registry.h"
#include "game/render/device/render_state.h"
#include "game/render/device/resources.h"
#include "game/render/geometry/frame_arena.h"
#include "game/render/lighting/shadow_targets.h"
#include "game/render/scene/view_projection.h"
#include "game/render/scene/scene_view_layout.h"
#include "game/render/scene/environment_map_renderer.h"
#include "game/render/scene/aimed_scene_camera.h"
#include "game/render/scene/scene_view.h"
#include "game/render/scene/frame_renderer.h"
#include "game/render/profiles/graphics_profile_runtime.h"
#include "game/render/capture/screenshot_service.h"
#include "game/render/scene/frontend_renderer.h"
#include "game/render/scene/scene_renderer.h"
#include "game/input/bindings/cursor_state.h"
#include "game/render/portsettings.h"
#include "platform/resolutions.h"
#include "game/frontend/widescreen.h"
#include "platform/render.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
int IsRunning_517a20();
void NFS_THISCALL MarkPackagesDirty_525a00(void* self);
}  // namespace nfs::frontend
namespace nfs::math {
void SubmitBlendedLevel();
}  // namespace nfs::math
namespace nfs::render::frame_render_flags {
constinit unsigned char frameTintPending{};
constinit unsigned char displayModeChangePending{};
}  // namespace nfs::render::frame_render_flags

namespace nfs::render {
void NFS_THISCALL BindParameters_6d4dc0(void* self);
void ePostDisplay_504d00();
}  // namespace nfs::render

namespace nfs::render {
unsigned FrameRenderer::layoutWidth_ = 0;
unsigned FrameRenderer::layoutHeight_ = 0;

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

using VoidCallback = void();
using IntCallback = int();
using ObjectCallback = void NFS_THISCALL(void* self);
using WordCallback = void(unsigned value);

constexpr long kDeviceLost = static_cast<long>(::nfs::platform::render::RenderStatus::DeviceLost);
constexpr long kDeviceNotReset = static_cast<long>(::nfs::platform::render::RenderStatus::ResetRequired);

long double Wide(float value) {
    return static_cast<long double>(value);
}

float Narrow(long double value) {
    volatile float slot = value;
    return slot;
}

void* Device() {
    return NFS_OBJ(bss_00982BDC, .field_00);
}

long TestDevice() {
    void* device = Device();
    return ::nfs::platform::render::TestDevice(device);
}

void SetEffectFloat(unsigned handleOffset, float value) {
    unsigned char* const effect = reinterpret_cast<unsigned char*>(ShaderRegistry::ReadVolatile(0));
    void* fx = At<void*>(effect, 0x48);
    ::nfs::platform::render::MaterialSetFloat(static_cast<::nfs::platform::render::Material*>(fx),static_cast<::nfs::platform::render::MaterialParameter*>(reinterpret_cast<void*>(At<unsigned>(At<void*>(effect, 0x44), handleOffset))), value);
}

void RebindEffects() {
    ShaderRegistry::ReleaseEffects();
    ShaderTechniques::SelectAll();
    VisualTreatment* const bound = VisualTreatment::Publication();
    if (bound != nullptr) {
        ::nfs::Named<ObjectCallback>(&::nfs::render::BindParameters_6d4dc0)(bound);
    }
}

}  // namespace

void FrameRenderer::HandlePendingChanges() {
    ShadowTargets::Refresh();
    const unsigned char pendingSingleton = Global<unsigned char>(NFS_AT(data_00901AC8));
    Global<unsigned>(NFS_AT(bss_00982C80)) = 0;
    if (pendingSingleton != 0) {
        InitializeSkyLightingState();
        Global<unsigned char>(NFS_AT(data_00901AC8)) = 0;
    }
    if (NFS_OBJ(bss_00982B14) != 0) {
        RebindEffects();
        NFS_OBJ(bss_00982B14) = 0;
    }
    if (::nfs::render::frame_render_flags::DisplayModeChangePending() != 0) {
        RebindEffects();
        unsigned width;
        unsigned height;
        DeviceResources::ReadConfiguredDimensions(width, height);
        const unsigned format =
            ::nfs::platform::resolutions::CurrentRefresh();
        DeviceResources::ConfigureDisplayMode(width, height, format);
        DeviceResources::ResetDevice();
        ::nfs::render::frame_render_flags::DisplayModeChangePending() = 0;
    }
    NFS_OBJ(bss_00982BB8) = 0;
    if (NFS_OBJ(bss_00982BC0) != 0) {
        NFS_OBJ(bss_00982BB8) = 2;
        NFS_OBJ(bss_00982BBC) = 0;
    } else if (NFS_OBJ(bss_00982BBC) != 0) {
        NFS_OBJ(bss_00982BB8) = 1;
    }
}

void FrameRenderer::UpdateFrontendLayout() {
    // WidescreenFix onResChange: invalidate loaded FE packages through
    // 0x00525A00 after publishing the new backbuffer dimensions. Retry if
    // the front end is not ready yet; unchanged frames do not walk packages.
    const unsigned width = ::nfs::frontend::widescreen::Width();
    const unsigned height = ::nfs::frontend::widescreen::Height();
    if ((width != layoutWidth_ || height != layoutHeight_) && NFS_OBJ(publishedFrontendController)) {
        ::nfs::Named<ObjectCallback>(&::nfs::frontend::MarkPackagesDirty_525a00)(
            NFS_OBJ(publishedFrontendController));
        layoutWidth_ = width;
        layoutHeight_ = height;
    }
}

void FrameRenderer::PrepareViews() {
    SceneViewLayout::Update();
    switch (NFS_OBJ(data_009017F4)) {
    case 0:
        NFS_OBJ(bss_00982B34) = 1;
        NFS_OBJ(bss_009A3A34) = 1;
        Global<unsigned>(NFS_AT(bss_00982AE0)) = 2;
        break;
    case 1:
        NFS_OBJ(bss_00982B34) = 1;
        NFS_OBJ(bss_009A3A34) = 1;
        Global<unsigned>(NFS_AT(bss_00982AE0)) = 1;
        break;
    case 2:
        NFS_OBJ(bss_00982B34) = 1;
        NFS_OBJ(bss_009A3A34) = 1;
        Global<unsigned>(NFS_AT(bss_00982AE0)) = 0;
        break;
    case 3:
        NFS_OBJ(bss_00982B34) = 0;
        NFS_OBJ(bss_009A3A34) = 0;
        Global<unsigned>(NFS_AT(bss_00982AE0)) = 0;
        break;
    default:
        break;
    }
    if (NFS_OBJ(data_009017B8) != 0) {
        EnvironmentMapRenderer::UpdateCameras();
    }
    auto* const views = SceneViewRegistry::Data();
    for (unsigned index = 0; index < SceneViewRegistry::Count; ++index) {
        auto* const view = ::nfs::Opaque(views + index);
        auto* const projection = static_cast<ViewProjectionPrefix*>(view->platform);
        if (index == 8) {
            AimedSceneCamera::Update(*view, 0);
        }
        if (At<unsigned char>(view, 0x8) != 0 || index >= 0x12) {
            const unsigned nearBits =
                view->index == 3 ? NFS_OBJ(data_00901AC4) : 0;
            const ProjectionConfiguration configuration{
                __builtin_bit_cast(float, nearBits), 15000.0f, true};
            ViewProjection::Configure(*projection, *view, configuration);
        }
    }
    RenderState::ApplyDefaults();

}

void FrameRenderer::ConfigureDepthOfField() {
    bool focus = false;
    if (NFS_OBJ(data_009017F0) != 0) {
        unsigned char* const source =
            static_cast<unsigned char*>(NFS_OBJ(bss_00919650, .field_40));
        float nearDepth = At<float>(source, 0xb4);
        float farDepth = At<float>(source, 0xb8);
        if (!(nearDepth == 0.0f) || !(farDepth == 0.0f)) {
            if (nearDepth < 0.0f) {
                nearDepth = 0.0f;
            }
            if (farDepth < 0.0f) {
                farDepth = 8.0f;
            }
            NFS_OBJ(bss_00982B24) = 1;
            SetEffectFloat(0x5c4, 1.0f / 1024.0f);
            const float farScaled =
                Narrow(Wide(farDepth) *
                             NFS_OBJ(defaultAlphaMaterial, .field_00));
            const float nearScaled =
                Narrow(Wide(nearDepth) *
                             NFS_OBJ(sharedFloatOne1024th));
            const float inverse = Narrow(
                Wide(NFS_OBJ(sharedUnitAndBaseInterface, .unity)) /
                (Wide(farDepth) *
                 static_cast<long double>(NFS_OBJ(rdata_008B00B8))));
            SetEffectFloat(0x2f4, inverse);
            const float sum = Narrow(
                -((Wide(nearScaled) + farScaled) * inverse));
            SetEffectFloat(0x31c, sum);
            const float difference = Narrow(
                (Wide(nearScaled) - farScaled) * inverse);
            SetEffectFloat(0x344, difference);
            NFS_OBJ(bss_00982B25) = 1;
            focus = NFS_OBJ(bss_00982B24) != 0;
        } else {
            NFS_OBJ(bss_00982B24) = 0;
        }
    } else {
        NFS_OBJ(bss_00982B24) = 0;
    }
    if (!focus) {
        NFS_OBJ(bss_00982B25) = 0;
    }

}

void FrameRenderer::RenderScene() {
    long level = TestDevice();
    if (level == kDeviceNotReset) {
        level = DeviceResources::ResetDevice();
    }
    if (level == 0) {
        void* device = Device();
        if (!profiles::PrepareGraphicsProfileFrame(device) ||
            ::nfs::platform::render::BeginFrame(device) < 0) return;
        // One emission gate update per display frame, after profile commit.
        // ApplyDefaults is also called for individual views and effect passes.
        xbox360_particles::BeginFrame();
        ApplyXbox360NisWeather();
        LiveRenderPass().tintMode = 2;
        ::nfs::platform::render::native::SetPerfPass(device, ::nfs::platform::perf::Pass::Frontend);
        FrontendRenderer::Render(false);
        if (static_cast<unsigned char>(
                ::nfs::Named<IntCallback>(&::nfs::frontend::IsRunning_517a20)()) == 0) {
            const unsigned last = ::nfs::Opaque(NFS_AT(bss_00919730));
            for (unsigned address = ::nfs::Opaque(NFS_AT(bss_00919650));
                 address <= last; address += 0x70) {
                unsigned char* const view =
                    ::nfs::Opaque(reinterpret_cast<unsigned char*>(address));
                if (At<unsigned char>(view, 0x8) != 0) {
                    reinterpret_cast<SceneView*>(view)->PrepareLighting();
                }
            }
            if (static_cast<volatile unsigned&>(
                    ::nfs::game::ProcessState::QuitRequestWord()) == 0u) {
                RenderState::ApplyDefaults();
            }
            ::nfs::platform::render::native::SetPerfPass(device, ::nfs::platform::perf::Pass::Scene);
            ::nfs::render::SceneRenderer::RenderFrame();
            ::nfs::Named<VoidCallback>(&::nfs::math::SubmitBlendedLevel)();
        }
        ::nfs::platform::render::native::SetPerfPass(device, ::nfs::platform::perf::Pass::Frontend);
        FrontendRenderer::Render(true);
        device = Device();
        // FixHUD's end-scene pillarboxes: only loading/splash and active movies.
        if (::nfs::frontend::widescreen::InLoadingScreen ||
            Global<::nfs::video::MoviePlayer*>(NFS_ADDR(::nfs::video::MoviePlayback().player)) != nullptr) {
            const unsigned width = ::nfs::frontend::widescreen::Width();
            const unsigned height = ::nfs::frontend::widescreen::Height();
            const float pillar = (static_cast<float>(width) - static_cast<float>(height) * (16.0f / 9.0f)) * 0.5f;
            if (pillar > 0.0f) {
                struct Rect { int left, top, right, bottom; };
                const int edge = static_cast<int>(pillar);
                const Rect bars[2] = {{0, 0, edge, static_cast<int>(height)},
                    {static_cast<int>(width) - edge, 0, static_cast<int>(width), static_cast<int>(height)}};
                ::nfs::platform::render::Clear(device, 2, bars, 1u, 0xff000000u, 1.0f, 0u);
            }
        }
        ::nfs::platform::render::EndFrame(device);
    }
}

void FrameRenderer::PresentFrame() {
    FrameCounters::AverageBatchesPerSample();
    if (NFS_OBJ(screenshotRequested) != 0) {
        ScreenshotService::Capture(nullptr);
        NFS_OBJ(screenshotRequested) = 0;
    }
    ScreenshotService::Update();
    void* device = Device();
    ::nfs::platform::render::native::SetPerfPass(device, ::nfs::platform::perf::Pass::Present);
    if (::nfs::platform::render::Present(device) == kDeviceLost &&
        TestDevice() == kDeviceNotReset) {
        DeviceResources::ResetDevice();
    }
    if (NFS_OBJ(bss_009885C4) != 0) {
        ::nfs::CodeAt<VoidCallback>(0x006c6f20u)();
        NFS_OBJ(bss_009885C4) = 0;
    }
    ::nfs::CodeAt<VoidCallback>(0x006c6760u)();
    ::nfs::Named<VoidCallback>(&::nfs::render::ePostDisplay_504d00)();
    device = Device();
    ::nfs::platform::render::Clear(device, 0, nullptr, 7, 0, 1.0f, 0);
    ::nfs::render::FrameArena::Swap();
    const unsigned frame = ::nfs::render::RenderFrameStamp() + 1;
    ::nfs::render::RenderState::ForgetVertexBuffer();
    ::nfs::render::RenderState::ForgetIndexBuffer();
    ::nfs::render::RenderFrameStamp() = frame;
    ::nfs::input::CursorState::Global().SampleFrame();
}

// 0x006E7220: each phase completes before the next observes global state.
void FrameRenderer::RenderFrame() {
    HandlePendingChanges();
    UpdateFrontendLayout();
    PrepareViews();
    ConfigureDepthOfField();
    RenderScene();
    PresentFrame();
}

void RenderFrame_6e7220() { FrameRenderer::RenderFrame(); }

}  // namespace nfs::render

NFS_BIND_CODE(0x006e7220, nfs::render::RenderFrame_6e7220);
NFS_DIAGNOSTIC_CODE(0x006e7220, nfs::render::RenderFrame_6e7220);

#endif
