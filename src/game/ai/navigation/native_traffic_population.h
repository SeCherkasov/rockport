#pragma once
#include "game/car/vehicles/native_driving_vehicle.h"
#include "game/frontend/garage/native_player_car_catalog.h"
#include <memory>
#include <vector>
namespace nfs::world {struct WRoadNav;}
namespace nfs::ai {
// City traffic owns its cars, road navigators and authored population pattern.
// References returned here remain valid until the next Step/Initialize.
class NativeTrafficPopulation final {
public:
    NativeTrafficPopulation();
    ~NativeTrafficPopulation();
    bool Initialize(const std::filesystem::path&,float density,std::string& error,unsigned racePattern=0);
    bool Step(float,const car::DrivingWorld&,const car::NativeDrivingVehicle& player,std::string& error);
    void AppendVehicles(std::vector<car::NativeDrivingVehicle*>&);
    unsigned Count() const;
    unsigned Revision() const;
    void Flush();
    void LeaveRace();
    bool ModelEligible(unsigned key) const;
    bool InitialRoster(const float* position,std::vector<frontend::native::NativePlayerCarRide>& rides,std::string& error) const;
    void ObserveVisibility(unsigned index,bool visible);
    void SetExternalVehicles(std::span<car::NativeDrivingVehicle* const>);
    const frontend::native::NativePlayerCarRide& Ride(unsigned) const;
    const car::DrivingState& State(unsigned) const;
    const world::WRoadNav& Navigator(unsigned) const;
private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
}
