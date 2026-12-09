#include "game/world/original_data/world_object_slots.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/screen_presence.h"
#include "game/world/roads/trackstreamer.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/file/filesystem/data_location.h"
#include "game/frontend/garage/garage_car_preview.h"
#include "game/render/particles/emittersystem.h"
#include "game/memory/pools/slotpool_manager.h"
#include "game/render/textures/frontend_textures.h"
#include "game/render/scene/sky_environment.h"
#include "game/frontend/packages/package_manager.h"
#include "game/attrib/images/frontend_attributes.h"
#include "game/file/async/queued_file_service.h"
#include "game/frontend/loading/events.h"
#include "game/frontend/manager/resources.h"
#include "game/frontend/manager/manager.h"
#include "game/frontend/input/joy_input.h"
#include "game/audio/effects/audio_system.h"
#include "game/runtime/flow/manager.h"
#include "game/runtime/frame.h"
#include "game/file/bfile_system.h"
#include "game/file/cache/bfile_cache.h"
#include "game/file/cache/prefetch_worker.h"
#include "game/thread/timers.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
void NFS_THISCALL EAXSound_StopSND11(void*);
void UnloadFrontEnd_4d19f0();
}
namespace nfs::file {
unsigned THREAD_yield(unsigned milliseconds);
}
namespace nfs::world { void NFS_THISCALL CarLoader_UnloadEverything(void* self); }

namespace nfs::frontend {
void CloseViewer_56ad30();
namespace {
struct FadeCreation {
    void* storage;
    volatile bool constructed = false;
};
void ConstructFade(void* payload) {
    auto& creation = *static_cast<FadeCreation*>(payload);
    FadeScreenEvent::Construct(creation.storage, 1);
    creation.constructed = true;
}
void RetireFailedFade(void* payload) {
    auto& creation = *static_cast<FadeCreation*>(payload);
    // 667010 state 0 / 87a430 accounts for the raw arena event.
    if (!creation.constructed) message::EventArena::Account(creation.storage);
}
}  // namespace

void FEManager::ReleaseInput() {
    JoyInput::Current()->Deactivate();
    FEPackageManager* const packages = FEPackageManager::Current();
    packages->ReleaseAll(0);
    CloseViewer_56ad30();
    chyronCountdown = 0;
}

void FrontendResources::BeginUnloading() {
    void* const sound = audio::AudioSystem::Current();
    game::GameFlowManager::Current().state = 2;
    audio::EAXSound_StopSND11(sound);
    FEManager::Current()->ReleaseInput();
    render::FrontendTextures::UnloadCubeMap();
    GarageCarPreviewSession::Global().UnloadCars();
    world::CarLoader_UnloadEverything(reinterpret_cast<void*>(NFS_AT(carLoaderStorage)));

    auto* const fadeActive = Opaque(&::nfs::world::TrackStreamer::Current().field_b1);
    if (*fadeActive != 0) {
        void* const storage = message::EventArena::Allocate(0xc);
        if (storage != nullptr) {
            FadeCreation creation{storage};
            platform::RunWithRuntimeCleanup(ConstructFade, RetireFailedFade, &creation);
        }
        while (*Opaque(&::nfs::world::TrackStreamer::Current().field_b1) != 0) {
            game::UpdateLoadingFrame();
        }
        const char* const fadePackage = reinterpret_cast<const char*>(NFS_AT(rdata_00897404));
        if (NameExists_516b50(*OpaqueAt<void*>(NFS_AT(publishedFrontendController)), fadePackage)) {
            ScreenPackageStack::Current()->PopUncontrolledPackage(fadePackage);
        }
    }

    const unsigned queuedHead = NFS_AT(bss_00925B1C);
    if (*OpaqueAt<unsigned>(NFS_AT(bss_0092590C)) != 0 ||
        *reinterpret_cast<unsigned*>(queuedHead) != queuedHead) {
        file::QueuedFileService::BlockWhileBusy();
    }
    render::SkyEnvironment::Reset();
    CodeAt<void()>(0x00737980u)();
    audio::UnloadFrontEnd_4d19f0();
    file::ResourceFile::UnloadKind(2);

    FrontendResources::SynchronizeLanguageChunks(1, 0, 0, 0);
    render::EmitterSystem::Current().ClearTransientEffects();
    memory::SlotPoolManager::Current().ReclaimExpandedBlocks();
    attrib::FrontendAttributes::Unload();

    for (;;) {
        if (file::BFileSystem::PendingRequests() != 0) {
            thread::ServiceTimers();
            file::BFileSystem::ServiceCompletions();
        }
        if (file::BFileSystem::PendingRequests() == 0) break;
        file::THREAD_yield(8);
    }
    file::BFileCache::EvictUnused();

    auto& flow = game::GameFlowManager::Current();
    if (flow.asynchronous != 0) flow.asynchronous = 0;
    flow.pendingStep = CodeAddress<game::GameFlowManager::StepCallback>(0x00666f90u);
    flow.stepName = reinterpret_cast<const char*>(NFS_AT(rdata_008A922C));
    flow.stepArgument = nullptr;
    if (file::GameDataLocation::StreamingInstallFlag() != 0) {
        file::PrefetchWorker::Current().SetThreadRunning(0u);
    }
}
}  // namespace nfs::frontend

namespace nfs::frontend {
void NFS_THISCALL ReleaseInput_516f30(void* self) {
    static_cast<FEManager*>(self)->ReleaseInput();
}
}
NFS_BIND_CODE(0x00516f30, nfs::frontend::ReleaseInput_516f30);
NFS_DIAGNOSTIC_CODE(0x00516f30, nfs::frontend::ReleaseInput_516f30);

namespace nfs::init {
void BeginGameFlowUnloadingFrontEnd_667010() {
    frontend::FrontendResources::BeginUnloading();
}
}
NFS_BIND_CODE(0x00667010, nfs::init::BeginGameFlowUnloadingFrontEnd_667010);
NFS_DIAGNOSTIC_CODE(0x00667010, nfs::init::BeginGameFlowUnloadingFrontEnd_667010);
