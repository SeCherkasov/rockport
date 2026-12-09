#include "game/sim/quick_game_computation.h"
#include "core/original_data/shared/simulation_dispatch_tables.h"
#include "game/sim/world_update_name.h"
#include "game/ai/actions/registered_activity_tables.h"
#include "game/race/status/race_publication.h"
#include "game/init/world_load_names.h"
#include "game/math/vectors/vector_constants.h"
#include "core/hash.h"
#include "game/race/parameters/race_parameters.h"
#include "game/race/database/race_database.h"
#include "game/world/streaming/track_streamer_game_state.h"
#include "core/hook.h"
#include "game/world/streaming/track_streamer_loading.h"
#include "game/sim/interface_registry.h"
#include "game/sim/quick_game.h"
#include "game/world/roads/trackstreamer.h"

#include "game/memory/legacy/memory.h"
#include "game/message/queues/actionqueue.h"
#include "game/sim/system.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/numeric_primitives.h"
#include "core/original_data/shared/objects.h"
#include "core/original.h"
#include "game/init/original_data/objects.h"

namespace nfs::world {
void World_DEBUGStartLocation(float*, float*);
}
namespace nfs::sim {
namespace {
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
struct Lifetime {
    QuickGame* game;
    volatile int stage;
    bool constructing;
};
void* InterfaceAddress(const Lifetime& lifetime, unsigned offset) {
    const unsigned address = reinterpret_cast<unsigned>(lifetime.game);
    return reinterpret_cast<void*>(lifetime.constructing || address != 0u
        ? address + offset : 0u);
}
void ReleaseRemaining(void* payload);
void ReleaseCredit(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    switch (lifetime.stage) {
    case 4:
        lifetime.stage = 3;
        GameStateInterface::ReleaseStorage(InterfaceAddress(lifetime, 0x60u));
        break;
    case 3:
        lifetime.stage = 2;
        VehicleCacheInterface::ReleaseStorage(InterfaceAddress(lifetime, 0x58u));
        break;
    case 2:
        lifetime.stage = 1;
        StateManagerInterface::ReleaseStorage(InterfaceAddress(lifetime, 0x50u));
        break;
    case 1:
        lifetime.stage = 0;
        TimeManagerInterface::ReleaseStorage(InterfaceAddress(lifetime, 0x48u));
        break;
    case 0:
        lifetime.stage = -1;
        lifetime.game->activity.Destroy();
        break;
    }
}
void ReleaseRemaining(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    if (lifetime.stage >= 0)
        platform::RunWithRuntimeCleanup(ReleaseCredit, ReleaseRemaining, payload);
}
void* Registry(QuickGame* game) {
    const unsigned address = reinterpret_cast<unsigned>(game);
    return reinterpret_cast<void*>(address != 0u ? address + 0x10u : 0u);
}
void PublishTables(QuickGame* game) {
    game->activity.object.table = NFS_AT(quickGameObjectDispatch);
    game->activity.object.taskInterface.table = NFS_AT(quickGameTaskDispatch);
    game->activity.activityInterface.link.table = NFS_AT(quickGameActivityDispatch);
    game->activity.listener.table = NFS_AT(quickGameListenerDispatch);
    game->timeInterface.table = NFS_AT(quickGameTimeDispatch);
    game->stateInterface.table = NFS_AT(quickGameStateDispatch);
    game->vehicleCache.table = NFS_AT(quickGameVehicleCacheDispatch);
}
void StreamStartPosition(QuickGame* game) {
    unsigned where[3];
    CopyQuickGameStreamingPosition(game->spawnPosition, where);
    auto* const streamer = &::nfs::world::TrackStreamer::Current();
    streamer->ClearStreamingPositions();
    streamer->SetStreamingPosition(0u, where);
    world::ServiceTrackStreamingGameState(streamer);
    ::nfs::world::AdvanceTrackLoadingTimed(static_cast<::nfs::world::TrackStreamer*>(streamer));
}
void ConstructGame(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    QuickGame* const game = lifetime.game;
    SimActivity::Initialize(game, 4u);
    lifetime.stage = 0;
    TimeManagerInterface::Initialize(&game->timeInterface, Registry(game));
    lifetime.stage = 1;
    StateManagerInterface::Initialize(&game->stateInterface, Registry(game));
    lifetime.stage = 2;
    VehicleCacheInterface::Initialize(&game->vehicleCache, Registry(game));
    lifetime.stage = 3;
    GameStateInterface::Initialize(&game->controlsInterface, Registry(game));
    game->controlsInterface.table = NFS_AT(quickGameControlsDispatch);
    PublishTables(game);
    game->unknown6c = 0u;
    game->gameBreaker = 0u;
    game->spawnPositionWords[0] = ::nfs::math::vectorConstants.ReadZeroVectorBits(0);
    game->spawnPositionWords[1] = ::nfs::math::vectorConstants.ReadZeroVectorBits(1);
    game->spawnPositionWords[2] = ::nfs::math::vectorConstants.ReadZeroVectorBits(2);
    lifetime.stage = 4;
    game->stage = 0u;
    game->actions = nullptr;
    const unsigned named = ::nfs::HashString_5cc240(
        reinterpret_cast<const char*>(NFS_AT(worldUpdateName)));
    auto* const system = Global<SimSystem* volatile>(NFS_AT(bss_009885E0));
    const unsigned key = named;
    const unsigned task = system->AddTaskEncoded(&key, 0x3f800000u,
        reinterpret_cast<unsigned>(game) + 8u, 0u, 0u);
    if (task != 0u) {
        const unsigned count = game->activity.object.taskCount;
        game->activity.object.taskCount = count + 1u;
    }
    game->task = reinterpret_cast<void*>(task);
    world::World_DEBUGStartLocation(game->spawnPosition, game->spawnHeading);
    auto* const race = ::nfs::race::RaceDatabase::ReadStartupRace(
        Global<::nfs::race::RaceDatabase* volatile>(::nfs::race::PublishedRaceDatabase::Address()));
    bool suppliedStart = false;
    if (race != nullptr) {
        auto* const gameplay = ::nfs::race::RaceParameters::ReadGameplayObject(race);
        using Attribute = const void* NFS_THISCALL(void*, unsigned, unsigned);
        const void* found = CodeAt<Attribute>(0x00454810u)(gameplay, 0xdec18d3eu, 0u);
        if (found == nullptr) {
            using Default = const void*(unsigned);
            found = CodeAt<Default>(0x006269b0u)(4u);
        }
        const char* const text = *static_cast<const char* const*>(found);
        if (text != nullptr && text[0] != '\0') {
            Global<volatile unsigned char>(NFS_ADDR(::nfs::world::TrackStreamer::Current().field_2b1)) = 1u;
            suppliedStart = true;
        }
    }
    if (!suppliedStart && Global<void* volatile>(NFS_AT(bss_009885E0)) != nullptr)
        StreamStartPosition(game);
    lifetime.stage = -1;
}
void DestroyGame(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    QuickGame* const game = lifetime.game;
    PublishTables(game);
    game->controlsInterface.table = NFS_AT(quickGameControlsDispatch);
    void* const task = game->task;
    lifetime.stage = 4;
    if (task != nullptr) game->activity.object.RemoveTask(task);
    message::ActionQueue* const actions = game->actions;
    if (actions != nullptr) {
        actions->Destroy();
        memory::PoolFree(actions, 0x28cu, nullptr);
    }
    Global<void* volatile>(NFS_AT(bss_0092C678)) = nullptr;
    game->controlsInterface.table = ::nfs::shared::BaseInterfaceTableAddress();
    void* const controlsRegistry = game->controlsInterface.registry;
    lifetime.stage = 3;
    static_cast<InterfaceRegistry*>(controlsRegistry)->Remove(&game->controlsInterface);
    lifetime.stage = 2;
    game->vehicleCache.table = NFS_AT(registeredAiInterfaceTables, offsetof(::nfs::copy::RegisteredAiInterfaceTables, vehicleCache));
    VehicleCacheInterface::ReleaseMembership(game->vehicleCache.MembershipToken());
    game->vehicleCache.table = ::nfs::shared::BaseInterfaceTableAddress();
    void* const cacheRegistry = game->vehicleCache.registry;
    static_cast<InterfaceRegistry*>(cacheRegistry)->Remove(&game->vehicleCache);
    game->stateInterface.table = ::nfs::shared::BaseInterfaceTableAddress();
    void* const stateRegistry = game->stateInterface.registry;
    lifetime.stage = 1;
    static_cast<InterfaceRegistry*>(stateRegistry)->Remove(&game->stateInterface);
    game->timeInterface.table = ::nfs::shared::BaseInterfaceTableAddress();
    void* const timeRegistry = game->timeInterface.registry;
    lifetime.stage = 0;
    static_cast<InterfaceRegistry*>(timeRegistry)->Remove(&game->timeInterface);
    lifetime.stage = -1;
    game->activity.Destroy();
}
struct FactoryLifetime {
    void* volatile allocated;
    volatile int stage;
    QuickGame* result;
};
void FreeUnconstructed(void* payload) {
    auto& lifetime = *static_cast<FactoryLifetime*>(payload);
    if (lifetime.stage >= 0) {
        lifetime.stage = -1;
        using AccountBlock = void(void*, unsigned);
        CodeAt<AccountBlock>(0x004028c0u)(lifetime.allocated, 0x90u);
    }
}
}  // namespace
QuickGame* QuickGame::Initialize(void* storage) {
    Lifetime lifetime{static_cast<QuickGame*>(storage), -1, true};
    platform::RunWithRuntimeCleanup(ConstructGame, ReleaseRemaining, &lifetime);
    return lifetime.game;
}
void QuickGame::Destroy() {
    Lifetime lifetime{this, -1, false};
    platform::RunWithRuntimeCleanup(DestroyGame, ReleaseRemaining, &lifetime);
}
QuickGame* QuickGame::Delete(unsigned flags) {
    volatile unsigned actualFlags = flags;
    return DeleteArgument(actualFlags);
}
QuickGame* QuickGame::DeleteArgument(const volatile unsigned& flags) {
    Destroy();
    const unsigned char captured = *reinterpret_cast<const volatile unsigned char*>(&flags);
    if ((captured & 1u) != 0u && this != nullptr)
        memory::PoolFree(this, 0x90u, nullptr);
    return this;
}
QuickGame* QuickGame::Create(unsigned first, unsigned second, unsigned third) {
    volatile unsigned firstCell = first, secondCell = second, thirdCell = third;
    return CreateArguments(firstCell, secondCell, thirdCell);
}
QuickGame* QuickGame::CreateArguments(const volatile unsigned& first,
                                    const volatile unsigned& second,
                                    const volatile unsigned& third) {
    struct Operation {
        FactoryLifetime lifetime;
        const volatile unsigned& first;
        const volatile unsigned& second;
        const volatile unsigned& third;
    } operation{{nullptr, -1, nullptr}, first, second, third};
    auto construct = +[](void* payload) {
        auto& op = *static_cast<Operation*>(payload);
        op.lifetime.allocated = memory::PoolAlloc(0x90u, nullptr);
        op.lifetime.stage = 0;
        if (op.lifetime.allocated != nullptr) {
            // The native caller copies three words after allocation; the fourth
            // outgoing word is unwritten. Initialize observes none of them.
            [[maybe_unused]] const unsigned copied[3] = {
                op.first, op.second, op.third};
            op.lifetime.result = QuickGame::Initialize(op.lifetime.allocated);
        }
        op.lifetime.stage = -1;
    };
    platform::RunWithRuntimeCleanup(construct, FreeUnconstructed, &operation);
    return operation.lifetime.result;
}
}  // namespace nfs::sim

namespace nfs::sim { void NFS_THISCALL Destroy_6f8970(void*); }

namespace nfs::sim {
// 0x006F9B80: native4; flags remain by value across destruction.
__attribute__((force_align_arg_pointer))
void* NFS_THISCALL QuickGame::DeleteWithDerivedInterfaces(void* storage, unsigned flags) {
    ::nfs::sim::Destroy_6f8970(storage);
    if ((flags & 1) != 0 && storage != nullptr) {
        memory::FastMemFree(memory::kFastMem, storage, 0x90, nullptr);
    }
    return storage;
}
} // namespace nfs::sim

NFS_BIND_CODE(0x006f9b80, nfs::sim::QuickGame::DeleteWithDerivedInterfaces);
NFS_DIAGNOSTIC_CODE(0x006f9b80, nfs::sim::QuickGame::DeleteWithDerivedInterfaces);

namespace nfs::sim {
const char* QuickGame::NativeTypeName() {
    return init::world_load_names::QuickGame.Text();
}
}  // namespace nfs::sim

NFS_BIND_CODE(0x006f88f0, nfs::sim::QuickGame::NativeTypeName);
NFS_DIAGNOSTIC_CODE(0x006f88f0, nfs::sim::QuickGame::NativeTypeName);
