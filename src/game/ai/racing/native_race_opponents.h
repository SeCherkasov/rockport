#pragma once
#include "game/car/vehicles/native_driving_vehicle.h"
#include "game/race/routes/native_race_route.h"
#include "game/frontend/garage/native_player_car_catalog.h"
#include <memory>

namespace nfs::ai {
// Vehicle owners publish PVehicle_GetDriverClass6880B0, interface slot58.
struct NativeRaceAvoidableVehicle {
    car::NativeDrivingVehicle* vehicle=nullptr;
    unsigned driverClass=0;
};
// Runtime opponents own the same physical vehicle as the player. Authored
// characters, vehicle names and grid placement come from the selected event.
class NativeRaceOpponents final {
public:
    NativeRaceOpponents();
    ~NativeRaceOpponents();
    NativeRaceOpponents(const NativeRaceOpponents&)=delete;
    NativeRaceOpponents& operator=(const NativeRaceOpponents&)=delete;
    bool Initialize(const std::filesystem::path& root,
                    const race::native::NativeQuickRaceEvent& event,
                    race::native::NativeRaceRoute& route,unsigned requestedOpponents,
                    const frontend::native::NativePlayerCarCatalog& catalog,std::string& error,
                    unsigned difficulty=0,bool catchUp=true,float adaptiveDifficulty=0,
                    bool careerMode=false,const frontend::native::NativePlayerCarRide* playerRide=nullptr,
                    std::span<const float> constructorPerformance={});
    bool Step(float elapsed,const car::DrivingWorld&,const car::NativeDrivingVehicle& player,
              const race::native::NativeRaceProgress& playerProgress,std::string& error,
              bool staging=false,bool beforeRaceStart=false);
    // RaceSession::Start replaces the action/navigation, retaining vehicle task phase.
    bool StartGridRace(std::string& error);
    // The animation/context gate blocks callbacks, not the registered task clock.
    void AdvanceScriptedTasks(float elapsed);
    bool PlaceOnGround(const car::DrivingWorld&,std::string& error);
    // Restore the saved grid without selecting another roster or reloading art.
    bool RestartDrag(const car::DrivingWorld&,std::string& error);
    void SaveStartPositions();
    void Clear();
    void AppendVehicles(std::vector<car::NativeDrivingVehicle*>&);
    void SetAvoidableVehicles(std::span<const NativeRaceAvoidableVehicle>);
    const car::DrivingPose& PlayerSpawn() const;
    unsigned Count() const;
    unsigned CharacterKey(unsigned index) const;
    unsigned CarKey(unsigned index) const;
    const frontend::native::NativePlayerCarRide& Ride(unsigned index) const;
    const car::DrivingState& State(unsigned index) const;
    const race::native::NativeRaceProgress& Progress(unsigned index) const;
    // KnockoutRacer611440 calls PVehicle::Deactivate6693C0. The inactive
    // owner remains available to standings, outside simulation/render lists.
    void Eliminate(unsigned index);
    bool Eliminated(unsigned index) const;
private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
}
