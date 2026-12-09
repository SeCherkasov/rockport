#include "game/race/routes/native_race_recovery.h"
#include "game/world/collision/world_queries.h"
#include <algorithm>
#include <cmath>

namespace nfs::race::native {
namespace {
bool Finite(const NativeRacePose& pose) {
    for(unsigned i=0;i<3;++i)
        if(!std::isfinite(pose.position[i])||!std::isfinite(pose.forward[i]))return false;
    return pose.forward[0]*pose.forward[0]+pose.forward[2]*pose.forward[2]>0;
}
car::DrivingPose Driving(const NativeRacePose& pose) {
    car::DrivingPose result;
    const float scale=1/std::hypot(pose.forward[0],pose.forward[1],pose.forward[2]);
    const float x=pose.forward[0]*scale,y=pose.forward[1]*scale,z=pose.forward[2]*scale;
    const float across=1/std::hypot(x,z),rx=z*across,rz=-x*across;
    result.transform={rx,0,rz,0, y*rz,z*rx-x*rz,-y*rx,0, x,y,z,0,
        pose.position[0],pose.position[1],pose.position[2],1};
    return result;
}
}
void NativeRaceRecovery::Append(const Record& record) {
    if(count_)index_=(index_+1)%history_.size();
    history_[index_]=record;
    count_=std::min<unsigned>(count_+1,history_.size());
}
bool NativeRaceRecovery::Initialize(const NativeRaceRoute& route,const car::DrivingPose& spawn,std::string& error) {
    if(route.Legs().empty()){error="invalid native race recovery route";return false;}
    if(!InitializeFreeRoam(spawn,error))return false;
    route_=&route;
    return true;
}
bool NativeRaceRecovery::InitializeFreeRoam(const car::DrivingPose& spawn,std::string& error) {
    Record seed;
    std::copy_n(spawn.transform.data()+12,3,seed.pose.position.begin());
    std::copy_n(spawn.transform.data()+8,3,seed.pose.forward.begin());
    if(!Finite(seed.pose)) {error="invalid native race recovery seed";return false;}
    route_=nullptr;count_=0;index_=0;Append(seed);error.clear();return true;
}
void NativeRaceRecovery::Observe(const NativeRaceProgress& progress,const car::DrivingState& body,
                                 const car::DrivingWorld& world) {
    if(!count_||progress.finished||body.loadedWheels!=4||!world.scene)return;
    Record record;record.distance=progress.distance;record.lap=progress.lap;record.nextPoint=progress.nextPoint;
    std::copy_n(body.body.data()+12,3,record.pose.position.begin());
    std::copy_n(body.body.data()+8,3,record.pose.forward.begin());
    if(!Finite(record.pose)||!std::isfinite(record.distance))return;
    float separation=0;
    for(unsigned i=0;i<3;++i) {const float d=record.pose.position[i]-history_[index_].pose.position[i];separation+=d*d;}
    if(!(separation>=4))return; // CanRecord 6A44F0's two metre spacing.
    if(route_){
        world::WRoadNav nav;route_->InitializeNavigator(nav,false);nav.laneType=5;
        if(!world::WRoadNav::InitializeAtPoint(&nav,record.pose.position.data(),record.pose.forward.data(),0,1))return;
        const auto leg=progress.CurrentLeg(*route_);
        if(leg>=route_->Legs().size())return;
        const auto& path=route_->Legs()[leg].segments;
        if(std::find(path.begin(),path.end(),unsigned(nav.segmentIndex))==path.end())return;
    }
    float height;
    if(!world::WorldHeightAtPoint(*world.scene,record.pose.position.data(),&height,nullptr)||
       !(std::abs(record.pose.position[1]-height)<3.5f))return;
    Append(record);
}
bool NativeRaceRecovery::SelectPose(const NativeRaceProgress& progress,const car::DrivingWorld& world,
                                    car::DrivingPose& output,std::string& error) const {
    if(!count_||!world.scene||!world.scene->defaultSurface) {error="native race recovery has no history or collision scene";return false;}
    const auto& record=Oldest();
    // A wrong-way car can already be behind the oldest retained pose. Refuse
    // that reset rather than awarding any distance or checkpoint travel.
    if(progress.finished||!std::isfinite(progress.distance)||record.distance>progress.distance||
       record.lap>progress.lap) {error="native race recovery would move ahead of race progress";return false;}
    NativeRacePose pose=record.pose;
    // FindNearestRoad 6A46F0 may reject projection and Reset6B08C0 still
    // restores the historical body pose. Preserve that path until the active
    // TrackPathManager barrier owner can validate lateral lane projections.
    float height;
    if(!world::WorldHeightAtPoint(*world.scene,pose.position.data(),&height,nullptr)||
       !(std::abs(pose.position[1]-height)<3.5f)) {error="native race recovery pose has no resident ground face";return false;}
    output=Driving(pose);error.clear();return true;
}
bool NativeRaceRecovery::Recover(const NativeRaceProgress& progress,car::NativeDrivingVehicle& vehicle,
                                 const car::DrivingWorld& world,std::string& error) {
    // Manual InputPlayer6A8870 passes flags1; Reset6B08C0 tests listener.slot14.
    if(vehicle.PenetrationSourceWord()!=0) {error="native race recovery is already active";return false;}
    car::DrivingPose pose;
    if(!SelectPose(progress,world,pose,error)||!vehicle.Reset(pose,error)||!vehicle.PlaceOnGround(world,error))return false;
    vehicle.CompleteManualReset();
    const auto prior=Oldest();
    count_=0;index_=0;Append(prior);error.clear();return true;
}
}
