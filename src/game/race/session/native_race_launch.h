#pragma once

#include "game/race/database/native_quick_race_catalog.h"
#include "game/frontend/garage/native_player_car_catalog.h"
#include "game/car/vehicles/native_driving_vehicle.h"
#include <optional>

namespace nfs::race::native {
enum class NativeDriveMode { QuickRace, CareerRace, FreeRoam, ChallengeSeries };
// The selection outlives the frontend package and its filtered track list.
struct NativeRaceLaunch {
    NativeDriveMode mode=NativeDriveMode::QuickRace;
    NativeQuickRaceEvent event;
    // Free roam has a world placement, independently of any selected race.
    std::optional<car::DrivingPose> spawn;
    float initialPlayerSpeed=0;
    float adaptiveDifficulty=0;
    std::uint32_t playerCarKey{};
    frontend::native::NativePlayerCarRide ride;
    // Successful QuickGame6EEE80 rate application, distinct from FE estimates.
    std::optional<std::array<float,3>> playerPerformanceOverride;
    // The FE selection remains the gauge-art owner when a scripted preset
    // replaces the driven car (HudLayoutResources::SelectLinesCollection).
    std::optional<std::uint32_t> hudCarRecordKey;
    unsigned careerBin = 14;
    unsigned opponents{};
    unsigned laps{};
    unsigned difficulty{};
    bool reverse{};
    unsigned traffic = 1;
    unsigned timeOfDay = 0;
    bool catchUp = true;
    bool cops = false;
    bool optionsInitialized = false;
    std::optional<bool> manualTransmission;
    // GameplayManager+111: Bounty requests PursueAtHeatLevel(0) on load.
    bool engagePursuit = false;
    std::array<float,7> playerUpgradeShares{};
};
// SelectPlayer6F2800 / PVehicle689820 apply the authored override to a fresh preset.
bool ApplyNativePlayerStartupRate(const std::filesystem::path&,unsigned rate,NativeRaceLaunch&,std::string& error);
// Resume uses the saved career car and a world placement. A career race
// requires an explicit selection from the available ordinary bin events.
bool PrepareCareerLaunch(const std::filesystem::path& root,
    std::span<const std::uint8_t> profile,
    const frontend::native::NativePlayerCarCatalog& cars,
    const NativeQuickRaceCatalog& races,NativeDriveMode mode,
    NativeRaceLaunch& out,std::string& error,std::uint32_t eventHash=0,bool safehouseExit=false);
}
