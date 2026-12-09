#pragma once
#include "game/car/vehicles/native_driving_vehicle.h"
#include "game/car/suspension/racer_steering.h"
#include "game/math/legacy/loaded_tyre.h"
#include <memory>
namespace nfs::attrib {class NativeDrivingAttributes;}
namespace nfs::car {
class NativeDrivingSteering {
public:
    NativeDrivingSteering(RigidBody&,std::array<std::array<unsigned,0x60>,4>& wheels);
    ~NativeDrivingSteering();
    bool Initialize(const attrib::NativeDrivingAttributes&,std::string& error);
    RacerSteeringContext& Context();
    void SetControls(const DrivingControls&);
    void SetPlayerSettings(bool stabilityControl);
    void SetHumanDriver(bool human);
    void SetTunings(const float* values);
    void ConfigureTyre(math::RacerTyreContext&) const;
    void BindGameBreakerCharge(void* owner,void(*charge)(void*,float));
private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
}
