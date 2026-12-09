#include "game/render/original_data/render_historical_records.h"
#include "game/render/geometry/render_pools.h"
#include "game/render/scene/scene_view_layout.h"
#include "core/original_data/dead/objects.h"
#include "game/render/scene/render_engine.h"
#include "game/render/scene/environment_map_camera.h"
#include "game/render/geometry/frame_arena.h"
#include "game/render/lighting/pooled_flare_renderer.h"
#include "game/anim/directory/resource_directory.h"
#include "game/anim/resources/animation_runtime.h"
#include "game/file/archives/stream_entry_requests.h"
#include "game/memory/pools/slotpool_manager.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::world { unsigned SimpleModelAnim_Init(); }
namespace nfs::render { int StartPlatform_6e69f0(); }

namespace nfs::render {
namespace {
template<class T> volatile T& Global(unsigned address) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(address);
}

using memory::SlotPool;
using memory::SlotPoolManager;

SlotPool* CreatePool(unsigned stride, unsigned count, unsigned name) {
    return SlotPoolManager::Current().Create(stride, count, name, 0);
}
}

void RenderEngine::Initialize() {
    // The retail 400 KiB bank exhausted during multi-view vehicle rendering:
    // light/matrix allocation then culled even nearby cars. Reserve both banks
    // up front so their addresses remain stable throughout deferred rendering.
    constexpr unsigned frameBytesPerBank = 2u * 1024u * 1024u;
    FrameArena::OpenBanks(frameBytesPerBank);
    SlotPool* const instances = CreatePool(0xa0, 0x20, NFS_AT_INT(rdata_00899DDC, 0x4));
    Global<SlotPool*>(NFS_AT(bss_00915F74)) = instances;
    instances->objects.flags &= ~2u;
    static_cast<SlotPool* volatile&>(ModelPoolSlot()) = CreatePool(0x18, 0xe74, NFS_AT_INT(rdata_00899D54));
    static_cast<SlotPool* volatile&>(TexturePackPoolSlot()) = CreatePool(0x20, 0x80, NFS_AT_INT(rdata_00899D6C, 0x4));
    file::StreamEntryRequests::InitializeSolids();
    SceneViewLayout::Initialize();
    ::nfs::FillWords(Global<void*>(NFS_AT(data_008F23E8)), 0, 0x2a);
    Global<SlotPool*>(NFS_AT(bss_00982A8C)) = CreatePool(0x80, 0xdc, NFS_AT_INT(lightMaterialPlatformInfoPoolName));
    PooledFlareRenderer::InitializeRecords();
    EnvironmentMapCamera::BindViews();
    anim::AnimationResources::InitializeEngine();
    world::SimpleModelAnim_Init();
    StartPlatform_6e69f0();
}

int RenderEngine::Shutdown() {
    // The original ready query is constant 1; the three intervening close
    // callbacks are empty. Preserve the order of the steps that own resources.
    anim::AnimationRuntime::Shutdown();
    SlotPoolManager::Current().Destroy(Global<SlotPool*>(NFS_AT(bss_00982A8C)));
    SlotPoolManager::Current().Destroy(static_cast<SlotPool* volatile&>(TexturePackPoolSlot()));
    static_cast<SlotPool* volatile&>(TexturePackPoolSlot()) = nullptr;
    SlotPoolManager::Current().Destroy(static_cast<SlotPool* volatile&>(ModelPoolSlot()));
    SlotPoolManager::Current().Destroy(Global<SlotPool*>(NFS_AT(bss_00915F74)));
    FrameArena::ReleaseBanks();
    return 1;
}

void InitEngine_5009d0() { RenderEngine::Initialize(); }
int CloseEngine_500a80() { return RenderEngine::Shutdown(); }

}  // namespace nfs::render

NFS_BIND_CODE(0x005009d0, nfs::render::InitEngine_5009d0);
NFS_DIAGNOSTIC_CODE(0x005009d0, nfs::render::InitEngine_5009d0);
NFS_BIND_CODE(0x00500a80, nfs::render::CloseEngine_500a80);
NFS_DIAGNOSTIC_CODE(0x00500a80, nfs::render::CloseEngine_500a80);
