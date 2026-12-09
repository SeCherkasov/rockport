#pragma once
#include <memory>
#include <span>

namespace nfs::ai {class NativePolicePopulation;}
namespace nfs::car {class NativeDrivingVehicle;}
namespace nfs::world {struct WorldQueryScene;}
namespace nfs::camera {
struct CameraFrame;
struct NativePursuitCameraAdmission {
    bool iceActive=false;
    bool momentsAllowed=false;
    bool cinematicActive=false;
    bool raceParameters=false;
    bool pursuitRace=false;
    float raceClock=0;
    bool dragster=false;
    bool playerOwner=false;
    bool secondaryBlendActive=false;
};

// Native owner of471BF0 ->469EC0 ->479DE0/479900 and kind7 TrackCameraMover.
// Scenery/ICE NativePursuitMoment has a separate owner and never emits this pulse.
class NativePursuitCamera final {
public:
    NativePursuitCamera();
    ~NativePursuitCamera();
    bool Request(const NativePursuitCameraAdmission&,void* context,
                 void(*postMomentEndAndSound)(void*));
    void Advance(float seconds,bool frontendHeld);
    bool TrackSelected() const;
    bool HudHidden() const;
    float CarriedDriveBlendDuration() const;
    void Suspend();
    bool Update(float seconds,const CameraFrame& drive,
                const float playerBody[16],const car::NativeDrivingVehicle&,
                const ai::NativePolicePopulation&,
                const world::WorldQueryScene&, unsigned targetPointOfView);
    const CameraFrame* RawFrame() const;
    unsigned TargetPointOfView() const;
private:
    struct State;
    std::unique_ptr<State> state_;
};
}
