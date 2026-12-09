#include "core/original_data/shared/simulation_dispatch_tables.h"
#include "game/race/session/online_game.h"
#include "game/math/vectors/vector_constants.h"

#include "game/memory/legacy/memory.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"


namespace nfs::race {
struct OnlineGame::Construction {
    OnlineGame* game;
    volatile int credit;
};

namespace {
void* Registry(OnlineGame* game) {
    const unsigned address = reinterpret_cast<unsigned>(game);
    return reinterpret_cast<void*>(address != 0u ? address + 0x10u : 0u);
}
struct Factory {
    void* volatile allocated;
    volatile bool armed;
    OnlineGame* result;
    const volatile unsigned& first;
    const volatile unsigned& second;
    const volatile unsigned& third;
};
void FreeUnconstructed(void* payload) {
    auto& factory = *static_cast<Factory*>(payload);
    if (factory.armed) {
        factory.armed = false;
        // Existing allocation-accounting cleanup: native 87F370, cdecl2/RET0.
        memory::FastMem::ReleaseBlock(factory.allocated, 0x84u);
    }
}
}  // namespace

void OnlineGame::ReleaseCredit(void* payload) {
    auto& construction = *static_cast<Construction*>(payload);
    OnlineGame* const game = construction.game;
    switch (construction.credit) {
    case 4:
        construction.credit = 3;
        sim::GameStateInterface::ReleaseStorage(&game->controlsInterface);
        break;
    case 3:
        construction.credit = 2;
        sim::VehicleCacheInterface::ReleaseStorage(&game->vehicleCache);
        break;
    case 2:
        construction.credit = 1;
        sim::StateManagerInterface::ReleaseStorage(&game->loadingInterface);
        break;
    case 1:
        construction.credit = 0;
        sim::TimeManagerInterface::ReleaseStorage(&game->timeInterface);
        break;
    case 0:
        construction.credit = -1;
        game->activity.Destroy();
        break;
    }
}
void OnlineGame::ReleaseRemaining(void* payload) {
    auto& construction = *static_cast<Construction*>(payload);
    if (construction.credit >= 0)
        platform::RunWithRuntimeCleanup(ReleaseCredit, ReleaseRemaining, payload);
}
void OnlineGame::InitializeInterfaces(Construction& construction) {
    sim::SimActivity::Initialize(this, 4u);
    construction.credit = 0;
    sim::TimeManagerInterface::Initialize(&timeInterface, Registry(this));
    construction.credit = 1;
    sim::StateManagerInterface::Initialize(&loadingInterface, Registry(this));
    construction.credit = 2;
    sim::VehicleCacheInterface::Initialize(&vehicleCache, Registry(this));
    construction.credit = 3;
    sim::GameStateInterface::Initialize(&controlsInterface, Registry(this));
    controlsInterface.table = NFS_AT(onlineGameControlsDispatch);
    PublishTables();
    loadingPhase = 0u;
    // Native copies each source word before fetching the next one.
    startPositionWords[0] = ::nfs::math::vectorConstants.ReadZeroVectorBits(0);
    startPositionWords[1] = ::nfs::math::vectorConstants.ReadZeroVectorBits(1);
    startPositionWords[2] = ::nfs::math::vectorConstants.ReadZeroVectorBits(2);
    construction.credit = 4;
}
void OnlineGame::PublishTables() {
    activity.object.table = NFS_AT(onlineGameObjectDispatch);
    activity.object.taskInterface.table = NFS_AT(onlineGameTaskDispatch);
    activity.activityInterface.link.table = NFS_AT(onlineGameActivityLinkDispatch);
    activity.listener.table = NFS_AT(onlineGameListenerDispatch);
    timeInterface.table = NFS_AT(onlineGameTimeDispatch);
    loadingInterface.table = NFS_AT(onlineGameLoadingDispatch);
    vehicleCache.table = NFS_AT(onlineGameVehicleCacheDispatch);
}
void OnlineGame::Construct(void* payload) {
    auto& construction = *static_cast<Construction*>(payload);
    OnlineGame* const game = construction.game;
    game->InitializeInterfaces(construction);
    const unsigned eventHash = game->SelectRaceStart();
    game->StreamStartPosition();
    PublishSession(eventHash);
    construction.credit = -1;
}
OnlineGame* OnlineGame::Initialize(void* storage) {
    Construction construction{static_cast<OnlineGame*>(storage), -1};
    platform::RunWithRuntimeCleanup(Construct, ReleaseRemaining, &construction);
    return construction.game;
}
OnlineGame* OnlineGame::Create(unsigned first, unsigned second, unsigned third) {
    volatile unsigned firstCell = first, secondCell = second, thirdCell = third;
    return CreateArguments(firstCell, secondCell, thirdCell);
}
OnlineGame* OnlineGame::CreateArguments(const volatile unsigned& first,
                                       const volatile unsigned& second,
                                       const volatile unsigned& third) {
    Factory factory{nullptr, false, nullptr, first, second, third};
    auto construct = +[](void* payload) {
        auto& operation = *static_cast<Factory*>(payload);
        operation.allocated = memory::PoolAlloc(0x84u, nullptr);
        operation.armed = true;
        if (operation.allocated != nullptr) {
            // Native copies the original three cells after allocation. The
            // fourth outgoing word is unwritten; Initialize reads no Param.
            [[maybe_unused]] const unsigned copied[3] = {
                operation.first, operation.second, operation.third};
            operation.result = OnlineGame::Initialize(operation.allocated);
        }
        operation.armed = false;
    };
    platform::RunWithRuntimeCleanup(construct, FreeUnconstructed, &factory);
    return factory.result;
}
}  // namespace nfs::race
