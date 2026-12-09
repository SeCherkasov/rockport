#pragma once
#include <memory>
namespace nfs::car { class NativeDrivingVehicle; }
namespace nfs::ai {
struct NativeRaceDriverBody;
struct NativeRaceDriverTarget;
class NativeRaceSteering final {
public:
    NativeRaceSteering();
    ~NativeRaceSteering();
    void SetHumanDrag(bool enabled);
    float Update(float elapsed,const NativeRaceDriverBody&,const NativeRaceDriverTarget&,
                 float targetSpeed,float steeringPeriod,const car::NativeDrivingVehicle&);
private:
    struct State;
    std::unique_ptr<State> state_;
};
}
