#pragma once
#include "game/nis/native_activity_scene.h"
#include "game/car/vehicles/native_driving_vehicle.h"
#include <memory>
namespace nfs::world {struct NativeSceneryRaceNis;}
namespace nfs::render {class NativeTrackArchive;}
namespace nfs::ai {class NativePolicePopulation;}
namespace nfs::nis {
// Kind4 owns a camera and the live player's ordinary racer goal. Simulation
// remains with the race session, including traffic, cops and detached objects.
class NativePursuitMoment final {
public:
    NativePursuitMoment();
    ~NativePursuitMoment();
    bool Offer(const std::filesystem::path&,const world::NativeSceneryRaceNis&,
               const render::NativeTrackArchive&,const world::WorldQueryScene&,
               car::NativeDrivingVehicle&,const ai::NativePolicePopulation&,
               float lastGameplayMoment,bool optionEnabled,std::string& error);
    bool Active() const;
    bool Drive(float dt,car::NativeDrivingVehicle&,car::DrivingControls&,std::string& error);
    bool Advance(float seconds,const car::NativeDrivingVehicle&,std::string& error);
    const NativeActivitySceneFrame* Frame() const;
    bool MotionBlurAllowed() const;
    bool Presented(car::NativeDrivingVehicle&,std::string& error);
    void Cancel(car::NativeDrivingVehicle&);
private:
    struct State;
    std::unique_ptr<State> state_;
};
}
