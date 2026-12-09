#pragma once

#include "game/race/session/native_rolling_start_driver.h"
#include "game/nis/native_activity_scene.h"
#include "game/math/geometry/native_legacy_geometry.h"
#include "game/math/vectors/spanvector.h"
#include "core/log.h"

namespace nfs::race::native {
// basicrace.prerace.stateexit selects a named ICE camera and forces the
// human's racer goal. racing.icecamerafinished releases that same live car.
class NativeFinalPursuitStart : public car::DrivingControlTask {
public:
    ~NativeFinalPursuitStart(){if(player_)driver_.Clear(*player_);}
    bool Load(const std::filesystem::path& root,std::string_view group,std::string_view name,
               world::NativeRoadNetwork& roads,const world::WorldQueryScene& collision,car::NativeDrivingVehicle& player,
               bool trace,std::string& error){
        nis::NativeActivityScenePlacement placement;
        placement.collision=&collision;
        Follow(player,placement.followedCar.data());placement.origin=placement.followedCar;
        if(!scene_.LoadNamedCameraPlayback(root,group,name,placement,error))return false;
        player_=&player;roads_=&roads;trace_=trace;group_=group;name_=name;
        std::copy_n(placement.followedCar.data()+12,3,previousPosition_.begin());
        previousSpeed_=0;return true;
    }
    bool Begin(std::string& error){
        if(!player_||begun_){error="startup ICE player is not ready";return false;}
        if(!driver_.Prepare(*roads_,*player_,error)||!scene_.StartNamedCameraPlayback(error))return false;
        begun_=true;driver_.Force(*player_);
        if(trace_)LogInfo("Native prerace ICE: forced=1 group=%.*s name=%.*s speed=%.6f",
            int(group_.size()),group_.data(),int(name_.size()),name_.data(),player_->State().speed);
        return true;
    }
    bool Begun()const{return begun_;}
    bool Active()const{return driver_.Active();}
    bool Drive(float seconds,car::DrivingControls& controls,std::string& error) override {
        return !Active()||driver_.Step(seconds,*player_,controls,error);
    }
    bool Advance(std::string& error,float seconds=0,bool cameraInTunnel=false){
        if(!Active())return true;
        if(scene_.Finished())return true;
        float followed[16];Follow(*player_,followed);
        float acceleration[3]{};
        // CameraAnchor::UpdateRange468FA0 differentiates scalar speed and
        // rotates that rate through the incoming anchor's first axis. A
        // derivative of the velocity vector would add spurious turn forces.
        const float speed=player_->State().speed;
        if(seconds>0)math::WithPrecision([&]<class Real>{
            const auto inverse=math::RoundCalculation<Real>(math::Calculation(1)/seconds);
            const float distance=math::StoreCalculation32(math::Distance3(previousPosition_.data(),followed+12));
            if(math::RoundCalculation<Real>(math::Calculation(distance)*inverse)<=300){
                const float rate=math::StoreCalculation32(math::RoundCalculation<Real>(
                    math::RoundCalculation<Real>(math::Calculation(speed)-previousSpeed_)*inverse));
                for(unsigned i=0;i<3;++i)acceleration[i]=math::StoreCalculation32(
                    math::RoundCalculation<Real>(math::Calculation(rate)*followed[i]));
            }
        });
        previousSpeed_=speed;std::copy_n(followed+12,3,previousPosition_.begin());
        return scene_.RefreshFollowedCar(followed,error,acceleration,cameraInTunnel)&&scene_.Advance(seconds,error);
    }
    // The driving mover publishes its first camera frame on the current
    // suspension before ICECameraFinished gives the human control back.
    void CompleteCameraHandoff() {
        if(!Active()||!scene_.Finished())return;
        driver_.Clear(*player_);
        if(trace_){const auto& body=player_->State();
            LogInfo("Native prerace ICE: finished=1 forced=0 scene=%.6f speed=%.6f position=%.6f,%.6f,%.6f heading=%.6f,%.6f",
                terminalTime_,body.speed,body.body[12],body.body[13],body.body[14],body.body[8],body.body[10]);
        }
    }
    const nis::NativeActivitySceneFrame* Frame()const{return Active()?scene_.Frame():nullptr;}
    bool MotionBlurAllowed()const{return scene_.MotionBlurAllowed();}
    bool Presented(std::string& error){
        const auto* frame=Frame();
        if(!frame)return true;
        if(!scene_.Presented(frame->serial,error))return false;
        if(scene_.Finished())terminalTime_=frame->sceneTime;
        return true;
    }
private:
    static void Follow(const car::NativeDrivingVehicle& player,float* out){
        const auto body=player.CinematicAnchorFrame();
        math::PermuteMatrixAxes(out,body.data());
        out[12]=body[14];out[13]=-body[12];out[14]=body[13];
    }
    world::NativeRoadNetwork* roads_=nullptr; // Borrowed from the live police owner.
    NativeRollingStartDriver driver_;
    nis::NativeActivityScene scene_;
    car::NativeDrivingVehicle* player_=nullptr;
    std::string group_,name_;
    bool trace_=false,begun_=false;
    float terminalTime_=0;
    std::array<float,3> previousPosition_{};
    float previousSpeed_=0;
};
}
