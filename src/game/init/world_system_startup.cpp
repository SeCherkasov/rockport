#include "game/memory/pools/fast_memory.h"
#include "game/init/world_load_startup.h"
#include "game/race/infractions/infraction_tracker.h"
#include "game/world/streaming/car_loader_pools.h"
#include "game/car/render/car_render_environment.h"
#include "game/camera/controllers/ice_manager.h"
#include "game/runtime/frame.h"
#include "game/sim/scheduler.h"
#include "game/attrib/database/race_database.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "game/memory/stomper.h"
#include "game/anim/initialization.h"
#include "game/world/initialization.h"
#include "core/original.h"
#include "core/original_data/dead/objects.h"
#include "game/file/original_data/objects.h"
#include "game/init/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/camera/controllers/ice_manager_storage.h"
#include "game/world/original_data/objects.h"
#include <bit>

namespace nfs::attrib {
void FrontendUnload();
void RebuildNormalisedSpanLists_683eb0();
}
namespace nfs::car {
void FindClass_66b690();
void InitStandardModels();
}
namespace nfs::sweep10 { void SetCurrentPointer9203a8(void* value); }
namespace nfs::world {
void InitWorld_7708f0();
void InitVehicleDamage_73eb20();
void* DebugWorldInit_741ed0();
}

namespace nfs::init {
namespace {
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
}

void WorldLoadStartup::InitializeScheduler() {
    const float step = game::SimulationFrameTime(std::bit_cast<float>(0x3c888889u));
    NFS_OBJ(data_00903290, .unk_00) = std::bit_cast<unsigned>(step);
    sim::Scheduler::Create(std::bit_cast<unsigned>(step));
}

void WorldLoadStartup::InitializeWorldData() {
    world::InitWorld_7708f0();
    sweep10::SetCurrentPointer9203a8(nullptr);
    attrib::FrontendUnload();
    attrib::GameplayManager::Create(reinterpret_cast<const char*>(NFS_AT(rdata_008A914C)));
    attrib::CreateRaceDatabase();
    attrib::GameplayManager::Current()->PrepareRuntimeStorage();
    race::InfractionTracker::Create();
}

void WorldLoadStartup::InitializeVehicleResources() {
    car::FindClass_66b690();
    car::CarRenderEnvironment::Initialize();
    car::InitStandardModels();
    world::CarLoaderPools::Initialize();
    world::InitVehicleDamage_73eb20();
    world::InitializeDebugVehicleSelection();
    world::DebugWorldInit_741ed0();
}

void WorldLoadStartup::InitializeSceneServices() {
    memory::InitializeStomper();
    attrib::RebuildNormalisedSpanLists_683eb0();
    anim::InitAnimCtrls();
    world::InitSpaceNodes();
    reinterpret_cast<camera::ICEManager*>(&NFS_OBJ(iceManagerStorage))->ConstructTables();
}

unsigned WorldLoadStartup::CompleteSystemInitialization() {
    volatile unsigned& counter = NFS_OBJ(fastMemoryPool, .grow_denied);
    const unsigned reply = counter + 1u;
    counter = reply;
    return reply;
}

unsigned WorldLoadStartup::InitializeSystems() {
    InitializeScheduler();
    InitializeWorldData();
    InitializeVehicleResources();
    InitializeSceneServices();
    return CompleteSystemInitialization();
}
}  // namespace nfs::init
