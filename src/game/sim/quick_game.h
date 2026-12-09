#pragma once
#include <cstddef>
#include "core/original.h"
#include "game/sim/activity.h"
#include "game/sim/manager_interfaces.h"
#include "game/sim/vehicle_cache_interface.h"

namespace nfs::message { struct ActionQueue; }

namespace nfs::sim {
struct QuickGameEntries;
struct QuickGameLifecycleEntries;
// Whole-object view. Physical task/time/state/controls entries originate at
// +8/+0x48/+0x50/+0x60; their boundary functions perform the adjustment.
struct __attribute__((may_alias)) QuickGame {
    static const char* NativeTypeName();
    SimActivity activity;
    TimeManagerInterface timeInterface;
    StateManagerInterface stateInterface;
    VehicleCacheInterface vehicleCache;
    GameStateInterface controlsInterface;
    void* volatile task;
    unsigned char volatile unknown6c;
    union { unsigned char volatile gameBreaker; unsigned char volatile recoveringTime; };
    unsigned char unknown6e[2];
    union { float spawnPosition[3]; unsigned volatile spawnPositionWords[3]; };
    float spawnHeading[3];
    unsigned volatile stage;
    message::ActionQueue* volatile actions;

    static QuickGame& FromInterface(void* face, unsigned offset) {
        return *reinterpret_cast<QuickGame*>(reinterpret_cast<unsigned>(face) - offset);
    }
    static QuickGame* Initialize(void* storage);
    static QuickGame* Create(unsigned first, unsigned second, unsigned third);
    void Destroy();
    static void* NFS_THISCALL DeleteWithDerivedInterfaces(void* storage, unsigned flags);
    QuickGame* Delete(unsigned flags);
    bool OwnsTask(void* candidate) const;
    void ResetRace();
    bool IsStateDone() const;
    void BeginState();
    int AdvanceState(int state);
    float ManageTime(float step, float current);
    static void ConfigureStartupRace();
    static void CreatePlayers();
    void CreateCars(const float* where);
    static bool ShouldPauseInput();

private:
    friend struct QuickGameEntries;
    friend struct QuickGameLifecycleEntries;
    static QuickGame* CreateArguments(const volatile unsigned& first,
                                     const volatile unsigned& second,
                                     const volatile unsigned& third);
    QuickGame* DeleteArgument(const volatile unsigned& flags);
    float ManageTimeArguments(const float& step, float& current);
};
static_assert(offsetof(QuickGame, activity) == 0);
static_assert(offsetof(QuickGame, timeInterface) == 0x48);
static_assert(offsetof(QuickGame, stateInterface) == 0x50);
static_assert(offsetof(QuickGame, vehicleCache) == 0x58);
static_assert(offsetof(QuickGame, controlsInterface) == 0x60);
static_assert(offsetof(QuickGame, task) == 0x68);
static_assert(offsetof(QuickGame, gameBreaker) == 0x6d);
static_assert(offsetof(QuickGame, recoveringTime) == 0x6d);
static_assert(offsetof(QuickGame, spawnPosition) == 0x70);
static_assert(offsetof(QuickGame, spawnHeading) == 0x7c);
static_assert(offsetof(QuickGame, stage) == 0x88);
static_assert(offsetof(QuickGame, actions) == 0x8c);
static_assert(sizeof(QuickGame) == 0x90);
}  // namespace nfs::sim
