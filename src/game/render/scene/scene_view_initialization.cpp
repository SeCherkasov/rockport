#include "game/camera/views/camera_static_frames.h"
#include "game/render/textures/surface_binding.h"
#include "game/world/scenery/screen_effect_views.h"
#include "game/memory/runtime_memory.h"
#include "game/render/scene/scene_view_layout.h"
#include "game/render/scene/scene_view.h"
#include "game/render/scene/view_projection.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"
namespace nfs::world {
void* NFS_THISCALL Construct_73d090(void*, void*);
void* NFS_THISCALL ResetFrameObject_749dc0(void*, unsigned, unsigned);
}
namespace nfs::render {
namespace {
template<class T> T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
}
namespace {

// 0x00652AC0 shares the canonical runtime allocation entry.
void* AllocateBlock(unsigned size) {
    return ::nfs::memory::runtime::Allocate(size);
}

// 0x00749DC0 receives the view address and selector as two DWORDs and
// returns the frame pointer with ret 8.
void* AttachWorldFrame(void* frame, SceneView& view) {
    using Attach = void* NFS_THISCALL(void*, unsigned, unsigned);
    const auto attach = ::nfs::Named<Attach>(&world::ResetFrameObject_749dc0);
    return attach(frame, reinterpret_cast<unsigned>(&view), 0u);
}

}  // namespace

// 0x006C06A0 (510 bytes, cdecl, no arguments).
//
// Builds the view set: six globals get their table pointers, two flags go up,
// and five objects are allocated and constructed in a fixed order.  The
// original wraps the whole run in an SEH frame with a per-object state index;
// the module is built with -fno-exceptions, so that frame is not reproduced.
//
// The two `*(unsigned*)object = <table address>' stores are transcribed as
// the original has them, including the fact that it does not re-check the
// pointer it has just tested: on the failure path the original writes through
// a null pointer too.
void SceneViewLayout::Initialize() {
    auto* const views = SceneViewRegistry::Data();
    auto& primaryView = SceneViewRegistry::Primary();
    auto& secondaryView = SceneViewRegistry::Secondary();
    auto& rearView = SceneViewRegistry::Rear();
    auto& effectView = SceneViewRegistry::PlayerEffect();
    auto& reflection = SceneViewRegistry::Reflection();
    auto& shadow = views[SceneViewRegistry::FirstShadow];
    views[0].camera = reinterpret_cast<void*>(NFS_AT(bss_009877F0));
    views[0].unknown60 = &SurfaceBindings::At(2);
    views[0].enabled = 1u;
    primaryView.camera = &::nfs::camera::CameraStaticFrames::PrimaryViewFrame();
    primaryView.unknown60 = &SurfaceBindings::Backbuffer();
    primaryView.enabled = 1u;

    void* raw = AllocateBlock(0x1e8u);
    void* built = (raw != nullptr) ? nfs::world::ResetScreenEffectFrame(static_cast<nfs::world::ScreenEffectFrame*>(raw)) : nullptr;
    primaryView.unknown64 = built;
    At<unsigned>(built, 0x00u) = reinterpret_cast<unsigned>(&primaryView);

    raw = AllocateBlock(0x5180u);
    void* const primary = (raw != nullptr)
        ? AttachWorldFrame(raw, primaryView)
        : nullptr;
    primaryView.unknown68 = primary;

    raw = AllocateBlock(0xcu);
    built = (raw != nullptr)
        ? nfs::world::Construct_73d090(raw, &primaryView)
        : nullptr;
    primaryView.unknown6c = built;
    secondaryView.camera = &::nfs::camera::CameraStaticFrames::SecondaryViewFrame();

    raw = AllocateBlock(0x1e8u);
    built = (raw != nullptr) ? nfs::world::ResetScreenEffectFrame(static_cast<nfs::world::ScreenEffectFrame*>(raw)) : nullptr;
    secondaryView.unknown64 = built;
    At<unsigned>(built, 0x00u) = reinterpret_cast<unsigned>(&secondaryView);

    raw = AllocateBlock(0x5180u);
    built = (raw != nullptr)
        ? AttachWorldFrame(raw, secondaryView)
        : nullptr;
    secondaryView.unknown68 = built;
    // The original reloads the primary publication after the secondary attach.
    void* const sharedFrame = primaryView.unknown68;

    reflection.enabled = 1u;
    rearView.enabled = 1u;
    effectView.enabled = 1u;
    shadow.enabled = 1u;
    reflection.camera = reinterpret_cast<void*>(NFS_AT(bss_009880E0));
    reflection.unknown60 = &SurfaceBindings::Backbuffer();
    rearView.camera = CameraPlatformState::RearViewFrame();
    rearView.unknown60 = &SurfaceBindings::RearView();
    rearView.unknown68 = sharedFrame;
    rearView.unknown6c = nullptr;
    effectView.unknown60 = &SurfaceBindings::At(1);
    effectView.camera = &::nfs::camera::CameraStaticFrames::PrimaryViewFrame();
    effectView.unknown68 = sharedFrame;
    shadow.unknown60 = &SurfaceBindings::At(4);
    shadow.camera = &::nfs::camera::CameraStaticFrames::ShadowViewFrame();
    shadow.unknown68 = sharedFrame;
}
}  // namespace nfs::render
namespace nfs::sweep29 {
void InstallViewSet_6c06a0() { render::SceneViewLayout::Initialize(); }
}
NFS_BIND_CODE(0x006c06a0, nfs::sweep29::InstallViewSet_6c06a0);
NFS_DIAGNOSTIC_CODE(0x006c06a0, nfs::sweep29::InstallViewSet_6c06a0);
