#pragma once

#include "game/sim/activity.h"
#include "game/sim/manager_interfaces.h"
#include "game/sim/vehicle_cache_interface.h"

namespace nfs::race {
struct OnlineGameEntries;

// The 0x84-byte allocation owns four registered interfaces after SimActivity.
// The world-loading view at +0x50 remains a separate accepted interface view.
struct __attribute__((may_alias)) OnlineGame {
    sim::SimActivity activity;
    sim::TimeManagerInterface timeInterface;
    sim::StateManagerInterface loadingInterface;
    sim::VehicleCacheInterface vehicleCache;
    sim::GameStateInterface controlsInterface;
    unsigned volatile loadingPhase;
    union { float startPosition[3]; unsigned volatile startPositionWords[3]; };
    union { float startHeading[3]; unsigned volatile startHeadingWords[3]; };

    static OnlineGame* Initialize(void* storage);
    static OnlineGame* Create(unsigned first, unsigned second, unsigned third);

private:
    friend struct OnlineGameEntries;
    struct Construction;
    static OnlineGame* CreateArguments(const volatile unsigned& first,
                                       const volatile unsigned& second,
                                       const volatile unsigned& third);
    static void Construct(void* payload);
    static void ReleaseRemaining(void* payload);
    static void ReleaseCredit(void* payload);
    void InitializeInterfaces(Construction& construction);
    void PublishTables();
    unsigned SelectRaceStart();
    void StreamStartPosition();
    static void PublishSession(unsigned eventHash);
};
static_assert(offsetof(OnlineGame, activity) == 0);
static_assert(offsetof(OnlineGame, timeInterface) == 0x48);
static_assert(offsetof(OnlineGame, loadingInterface) == 0x50);
static_assert(offsetof(OnlineGame, vehicleCache) == 0x58);
static_assert(offsetof(OnlineGame, controlsInterface) == 0x60);
static_assert(offsetof(OnlineGame, loadingPhase) == 0x68);
static_assert(offsetof(OnlineGame, startPosition) == 0x6c);
static_assert(offsetof(OnlineGame, startHeading) == 0x78);
static_assert(sizeof(OnlineGame) == 0x84);
}  // namespace nfs::race
