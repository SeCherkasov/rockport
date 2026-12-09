#include "game/world/original_data/world_object_slots.h"
#include "game/race/session/session_race_settings.h"
#include "game/audio/effects/audio_system.h"
#include "game/frontend/loading/events.h"
#include "game/frontend/manager/resources.h"
#include "game/frontend/manager/manager.h"
#include "game/runtime/flow/manager.h"
#include "game/runtime/frame.h"
#include "game/string/string.h"
#include "game/string/shared_string_pool.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/init/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
namespace {
struct LoadingScreenCreation {
    void* storage;
    volatile bool constructed = false;
};
void ConstructLoadingScreen(void* payload) {
    auto& creation = *static_cast<LoadingScreenCreation*>(payload);
    LoadingScreenEvent::Construct(creation.storage, 0);
    creation.constructed = true;
}
void RetireFailedLoadingScreen(void* payload) {
    auto& creation = *static_cast<LoadingScreenCreation*>(payload);
    // 664b80 state 0 / 87a350: account for the arena block, not heap free.
    if (!creation.constructed) message::EventArena::Account(creation.storage);
}
}  // namespace

void FrontendResources::BeginTransition() {
    game::GameFlowManager::Current().state = 1;
    race::SessionRaceSettings::Current().ResetDefaults();

    void* const storage = message::EventArena::Allocate(0xc);
    if (storage != nullptr) {
        LoadingScreenCreation creation{storage};
        platform::RunWithRuntimeCleanup(
            ConstructLoadingScreen, RetireFailedLoadingScreen, &creation);
    }

    FEManager* const manager = FEManager::Current();
    __builtin_memset(manager->unpluggedControllers, 0, 4);
    __builtin_memset(manager->unpluggedControllers + 4, 0, 4);
    game::UpdateLoadingFrame();

    using LoadingMode = void NFS_THISCALL(void*, int, int);
    CodeAt<LoadingMode>(0x0073a420u)(
        reinterpret_cast<void*>(NFS_AT(carLoaderStorage)), 0, 0);
    FrontendResources::SynchronizeLanguageChunks(1, 1, 0, 0);

    file::ResourceFile::Create(
        reinterpret_cast<const char*>(NFS_AT(rdata_008A9114)), 2, 0, 0, 0)
        ->BeginLoad(nullptr, 0);

    game::GameFlowManager::Current().BeginAsynchronousStage(
        reinterpret_cast<const char*>(NFS_AT(rdata_008A90E0)));

    file::ResourceFile* const back = file::ResourceFile::Create(
        reinterpret_cast<const char*>(NFS_AT(rdata_008A9100)), 2, 9, 0, 0);
    back->BeginLoad(reinterpret_cast<file::ResourceFile::Completion*>(
        CodeAddress(0x00662c00u)), 0);

    // This order differs from replacing the name: acquire allocation_name
    // before releasing name, then acquire the unpacked resource's name.
    back->allocation_flags = 0x2007;
    const char* const taken = str::SharedStringPool::Current().Allocate(
        reinterpret_cast<const char*>(NFS_AT(rdata_008A9100)));
    const char* const given = back->name;
    back->allocation_name = taken;
    str::SharedStringPool::Current().Release(given);
    back->name = str::SharedStringPool::Current().Allocate(
        reinterpret_cast<const char*>(NFS_AT(rdata_008A90CC)));
}

void FrontendResources::LoadPlatform(file::ResourceFile::Completion* completion,
                                     unsigned context) {
    char name[0x80];
    str::Copy(name, FEManager::Current()->PlatformFile());
    file::ResourceFile* const created = file::ResourceFile::Create(name, 2, 0, 0, 0);
    FEManager::Current()->loadedResource = created;
    auto* const resource = static_cast<file::ResourceFile*>(FEManager::Current()->loadedResource);
    resource->SetAllocation(0x2007, name);
    static_cast<file::ResourceFile*>(FEManager::Current()->loadedResource)
        ->BeginLoad(completion, context);
}

void FrontendResources::LoadPlatformAfterBundles() {
    game::GameFlowManager::Current().BeginAsynchronousStage(
        reinterpret_cast<const char*>(NFS_AT(rdata_008A8D68)));
    LoadPlatform(CodeAddress<file::ResourceFile::Completion*>(0x006597b0u), 0);
}

void FrontendResources::LoadAudioAfterPlatform() {
    game::GameFlowManager::Current().BeginAsynchronousStage(
        reinterpret_cast<const char*>(NFS_AT(rdata_008A8D68)));
    // The sound loader retains its two physical callback/context words.
    audio::AudioSystem::LoadFrontEnd(
        reinterpret_cast<unsigned>(&FrontendResources::CompleteAudioLoading), 0);
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x00664b80, nfs::frontend::FrontendResources::BeginTransition);
NFS_DIAGNOSTIC_CODE(0x00664b80, nfs::frontend::FrontendResources::BeginTransition);
NFS_BIND_CODE(0x00662b80, nfs::frontend::FrontendResources::LoadPlatform);
NFS_DIAGNOSTIC_CODE(0x00662b80, nfs::frontend::FrontendResources::LoadPlatform);
NFS_BIND_CODE(0x00662c00, nfs::frontend::FrontendResources::LoadPlatformAfterBundles);
NFS_DIAGNOSTIC_CODE(0x00662c00, nfs::frontend::FrontendResources::LoadPlatformAfterBundles);
NFS_BIND_CODE(0x006597b0, nfs::frontend::FrontendResources::LoadAudioAfterPlatform);
NFS_DIAGNOSTIC_CODE(0x006597b0, nfs::frontend::FrontendResources::LoadAudioAfterPlatform);
