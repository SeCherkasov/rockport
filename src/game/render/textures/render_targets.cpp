#include "game/render/scene/frame_render_flags.h"
#include "game/render/textures/render_targets.h"
#include "game/render/textures/cube_map_targets.h"
#include "game/render/textures/postprocess_targets.h"
#include "game/render/textures/road_reflection_targets.h"
#include "game/render/textures/scene_targets.h"
#include "game/render/lighting/shadow_targets.h"
#include "platform/render.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::render {
namespace {
template<class T> volatile T& Global(unsigned address) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(address);
}
}  // namespace

void RenderTargets::CaptureDefaultSurfaces() {
    // Hold the first device before resetting the current-target index.
    void* const device = Global<void*>(NFS_AT(bss_00982BDC));
    Global<unsigned>(NFS_AT(bss_00982A24)) = 0;
    ::nfs::platform::render::GetBackBuffer(device, reinterpret_cast<void**>(NFS_AT(bss_00982A28)));
    void* const currentDevice = Global<void*>(NFS_AT(bss_00982BDC));
    ::nfs::platform::render::GetDepthSurface(currentDevice,
        reinterpret_cast<void**>(NFS_AT(bss_00982A2C)));
}

void RenderTargets::Create() {
    CaptureDefaultSurfaces();
    if (Global<int>(NFS_AT(data_00901830)) > 0) ShadowTargets::Create();
    PostprocessTargets::Rebuild();
    CubeMapTargets::Create();
    RoadReflectionTargets::Create();
    SceneTargets::Create();
    RenderTargets::RebuildBindings();
    // The former 0x006C3A30 step is a bare RET in the supported original.
    ::nfs::render::frame_render_flags::EnvironmentViewsNeedClear() = 1;
}

// Startup and reset callers both discard the native cdecl0 result.
void SetupTargets_6bd7c0() { RenderTargets::Create(); }
}  // namespace nfs::render

NFS_BIND_CODE(0x006bd7c0, nfs::render::SetupTargets_6bd7c0);
NFS_DIAGNOSTIC_CODE(0x006bd7c0, nfs::render::SetupTargets_6bd7c0);
