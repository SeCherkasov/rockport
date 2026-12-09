#include "game/world/events/world_event_queue.h"
#include "game/init/build_identity.h"
#include "game/init/global_resource_load.h"
#include "game/init/world_load_startup.h"
#include "game/render/scene/render_engine.h"
#include "game/file/filesystem/data_location.h"
#include "game/runtime/initialization.h"
#include "game/runtime/startup_services.h"
#include "game/audio/effects/audio_system.h"
#include "game/render/geometry/render_pools.h"
#include "game/render/lifecycle.h"
#include "game/frontend/packages/package_manager.h"
#include "game/frontend/online/frontend_startup.h"
#include "game/race/session/session_race_settings.h"
#include "game/memory/heap/general_heap.h"
#include "game/time/clock.h"
#include "game/file/async/queued_file_service.h"
#include "game/file/archives/resource_file.h"
#include "game/frontend/input/joy_input.h"
#include "game/frontend/database/frontend_database.h"
#include "game/string/shared_string_pool.h"
#include "game/memory/pools/pooled_list_nodes.h"
#include "game/input/replay/session.h"
#include "game/message/io_module.h"
#include "game/message/events/arena.h"
#include "game/message/observer_slots.h"
#include "game/race/startup.h"

#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/dead/objects.h"
#include "game/file/original_data/objects.h"
#include "game/init/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::dead {
unsigned ClearAndIdentity();
void NFS_THISCALL Reset_6bcc80(void* self, unsigned, unsigned);
}  // namespace nfs::dead
namespace nfs::memory {
void HeapReservePool(int pool_index);
}  // namespace nfs::memory

namespace nfs::game {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
}  // namespace

void GameServices::InitializeMemoryAndStartup(int argc, char** argv) {
    // Preserve the callback identity; removing its empty body is not a
    // reason to change the callback slot observed by legacy consumers.
    NFS_OBJ(bss_0091DD84) = CodeAddress(0x0064a650u);
    ::nfs::memory::HeapReservePool(7);
    ::nfs::memory::HeapReservePool(8);
    ::nfs::memory::GeneralHeap::InitializePersistentPool(0x1000u);
    ::nfs::time::bInitTicker(60000.0f);
    NFS_OBJ(bss_009257FC, .unk_00) = ::nfs::time::ReadTicker();
    ::nfs::str::SharedStringPool::Current().Initialize(0x8000u);
    StartupServices::Initialize(argc, argv);
    ::nfs::init::BuildIdentity::ReadRegion();

    // Preserve the optional file check before subsystem initialization.
    ::nfs::file::GameDataLocation::StartArchives();

    // The legacy reset keeps two ignored stack words, without a domain
    // argument contract of its own. Preserve their transport unchanged.
    ::nfs::dead::Reset_6bcc80(&NFS_OBJ(bss_009883A4),
                            static_cast<unsigned>(argc), reinterpret_cast<unsigned>(argv));
    ::nfs::memory::PooledListNodes::Initialize(0x1800u);
}

void GameServices::InitializeServicesAndGlobalData() {
    ::nfs::race::SessionRaceSettings::InitializeStartupTrack();
    ::nfs::replay::InitializeReplay();
    ::nfs::replay::CurrentSession().SeedRandom();
    ::nfs::file::QueuedFileService::InitializeRequestPool();
    ::nfs::world::WorldEventQueue::InitializePools();
    ::nfs::dead::ClearAndIdentity();
    ::nfs::render::RenderEngine::Initialize();
    ::nfs::render::RenderPools::OpenEmitterPools();
    ::nfs::file::ResourceLoading::InitializeFilePool();
    ::nfs::audio::AudioSystem::Initialize();
    ::nfs::frontend::FEPackageManager::EnsureCurrent();
    ::nfs::init::GlobalResourceLoad::LoadStartupBundle();
    ::nfs::frontend::FrontendStartup::Initialize();
    ::nfs::init::GlobalResourceLoad::LoadGlobalChunks();
    ::nfs::frontend::cFrontendDatabase::Create();
}

void GameServices::InitializeInputAndManagers() {
    ::nfs::race::RaiseStartupFlagIfClear();

    ::nfs::message::InputModule::Acquire()->CollectDevices();
    ::nfs::frontend::InitializeJoyInput();
    ::nfs::message::InputModule::Acquire()->SetEnabled(1);
    ::nfs::message::EventArena::Initialize();
    ::nfs::message::CreateObserverSlotTable();
}

// 0x00665FC0: cdecl with two stack words and a plain ret.
unsigned GameServices::Initialize(int argc, char** argv) {
    InitializeMemoryAndStartup(argc, argv);
    InitializeServicesAndGlobalData();
    InitializeInputAndManagers();
    return init::WorldLoadStartup::InitializeSystems();
}

void GameServices::Shutdown() {
    // This is the native 666550 order, not a reverse traversal of startup.
    // Renderer shutdown also closes the file service before observers retire.
    render::ShutdownRenderer();
    message::ReleaseObserverSlotTable();
}

}  // namespace nfs::game

NFS_BIND_CODE(0x00665fc0, nfs::game::GameServices::Initialize);
NFS_DIAGNOSTIC_CODE(0x00665fc0, nfs::game::GameServices::Initialize);
