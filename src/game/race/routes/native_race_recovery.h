#pragma once
#include "game/car/vehicles/native_driving_vehicle.h"
#include "game/race/routes/native_race_route.h"

namespace nfs::race::native {
// ResetCar 6A41E0/6A44F0/6B08C0: four safe poses, oldest first.
// The route and world owners must outlive this history. Progress is read only;
// the session disarms its crossing sample after applying a recovered pose.
class NativeRaceRecovery {
public:
    bool Initialize(const NativeRaceRoute&,const car::DrivingPose&,std::string& error);
    bool InitializeFreeRoam(const car::DrivingPose&,std::string& error);
    const std::array<float,3>& RecoveryPosition() const {return Oldest().pose.position;}
    void Observe(const NativeRaceProgress&,const car::DrivingState&,const car::DrivingWorld&);
    bool SelectPose(const NativeRaceProgress&,const car::DrivingWorld&,
                    car::DrivingPose&,std::string& error) const;
    bool Recover(const NativeRaceProgress&,car::NativeDrivingVehicle&,
                 const car::DrivingWorld&,std::string& error);
    unsigned Count() const { return count_; }
private:
    struct Record {
        NativeRacePose pose;
        float distance=0;
        unsigned lap=0,nextPoint=1;
    };
    const NativeRaceRoute* route_=nullptr;
    std::array<Record,4> history_{};
    unsigned count_=0,index_=0;
    const Record& Oldest() const {return history_[count_==history_.size()?(index_+1)%history_.size():0];}
    void Append(const Record&);
};
}
