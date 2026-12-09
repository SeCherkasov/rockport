#pragma once

#include "game/world/roads/native_road_network.h"
#include "game/race/session/native_human_driver_clock.h"
#include "platform/framepacing.h"
#include "game/attrib/images/native_driving_attributes.h"
#include "game/ai/racing/native_race_driver.h"
#include "game/ai/racing/native_race_navigation.h"
#include "game/ai/racing/native_race_performance.h"
#include "game/car/vehicles/native_driving_vehicle.h"
#include "game/math/precision_arithmetic.h"
#include "core/hash.h"
#include <algorithm>
#include <bit>
#include <cmath>
#include <cstring>

namespace nfs::race::native {
// PlayerAIControl6123B0 -> Human4291C0 -> Human42F140's racer branch.
// This owns only the live player's driver/navigation histories. The session
// continues to own the real car, world and the resource-backed ICE completion event.
class NativeRollingStartDriver {
public:
    bool Prepare(world::NativeRoadNetwork& roads,car::NativeDrivingVehicle& player,std::string& error) {
        movement_=roads.Navigation();
        search_={roads.Search(),[](const world::WRoadNav& nav,int segment) {
            return ai::NativeRaceTrailContains(const_cast<world::WRoadNav&>(nav),unsigned(segment),true);
        },nullptr};
        navigation_.navigationMode=2;navigation_.field_2da=0xffff;
        navigation_.searchBindings=&search_;
        movement_.updateTrail=ai::UpdateNativeRaceTrail;
        navigation_.movementBindings=&movement_;
        navigation_.field_7c=1;
        navigation_.field_54=1;
        navigation_.field_88=player.HalfExtents()[0];
        trail_.ring.capacity=32;trail_.ring.lastIndex=-1;
        navigation_.cookieTrail=&trail_.ring;navigation_.trailEnabled=1;
        world::WRoadNav::SetPathPolicy(&navigation_,1);
        const auto& body=player.State().body;
        // PrepareVehicle selects drive mode 2. ResetDriveToNavigation (422610)
        // measures the car's lateral position and snaps to a selectable lane.
        if(!world::WRoadNav::InitializeAtPoint(&navigation_,body.data()+12,body.data()+8,0,1)) {
            error="rolling player cannot be seated on its real road";return false;
        }
        navigation_.SnapToSelectableLane();
        const auto& attributes=player.Attributes();
        const auto driver=attributes.Value(HashString("pvehicle"),attributes.Record(attrib::ReferenceKey::Vehicle).key,0x22515733u);
        tuning_.strength=std::bit_cast<float>(Word(attributes.Value(Word(driver),Word(driver,4),0xec57e16bu)));
        accelerationStrength_=std::bit_cast<float>(Word(attributes.Value(Word(driver),Word(driver,4),0xcc320329u)));
        if(!(tuning_.strength>0) || !std::isfinite(tuning_.strength) ||
           !(accelerationStrength_>0) || !std::isfinite(accelerationStrength_)) {
            error="rolling player has no authored racer driver tuning";return false;
        }
        if(!performance_.Initialize(attributes,error))return false;
        // Human retains AIPerp409060's skill1; it is still the player, with
        // the same installed upgrades and a temporary racer control owner.
        tuning_.skill=1.f;
        driver_.BeginRoadAction(Observe(player));
        prepared_=true;
        return true;
    }
    void Force(car::NativeDrivingVehicle& player) {
        if(!prepared_ || active_)return;
        humanClock_={};targetReady_=false;
        player.SetPlayerAIControl(true);active_=true;
    }
    void Clear(car::NativeDrivingVehicle& player) {
        if(!active_)return;
        player.SetPlayerAIControl(false);active_=false;
    }
    bool Active() const {return active_;}
    bool Step(float dt,car::NativeDrivingVehicle& player,car::DrivingControls& controls,std::string& error) {
        if(!active_)return true;
        const float elapsed=humanClock_.Advance(dt,platform::SelectedSimulationRate());
        if(!(elapsed>0) && !targetReady_) {controls={};return true;}
        const auto observed=Observe(player);
        const auto& parameters=player.Parameters();
        tuning_.maximumSpeed=parameters.maxSpeed;
        tuning_.minimumGrip=parameters.minGrip;tuning_.maximumGrip=parameters.maxGrip;
        tuning_.steeringPeriod=parameters.steeringPeriod;
        tuning_.potentialAcceleration=math::WithPrecision([&]<class Real> {
            return math::StoreCalculation32(math::RoundCalculation<Real>(
                math::Calculation(performance_.Acceleration(std::max(observed.speed,driver_.SpeedLimit())))*accelerationStrength_));
        });
        if(elapsed>0) {
            // Human42F140 runs RaceActionUpdate (428720) on its own subject
            // at period 1/2, publishing both speed and navigation target.
            // OnDriving408690 subsequently consumes that target every tick.
            ai::RecoverNativeRaceRoadPath(navigation_,observed.matrix.data()+12,observed.matrix.data()+8,driver_.LookAhead(observed.speed));
            if(!driver_.Navigate(navigation_,observed,target_,error)) {
                // Keep the actual failed-path stop; no synthetic road is used.
                std::copy_n(observed.matrix.data()+12,3,target_.position.begin());
                target_.stopped=true;error.clear();
            }
            targetReady_=true;
        }
        // Unlike Human's think callback, IVehicleAI::OnDriving runs at the
        // full physics rate (408690 -> 42A390/42A0B0).
        // Advance PID histories with this tick; hold only the target in between.
        const auto input=driver_.Update(dt,observed,target_,tuning_,player,elapsed);
        driver_.ResetRecoveredNavigation(navigation_);
        controls={input.throttle,input.brake,input.steer,input.handbrake,false,0};
        return true;
    }
private:
    static unsigned Word(std::span<const unsigned char> bytes,unsigned offset=0) {
        unsigned value=0;if(offset<=bytes.size() && bytes.size()-offset>=4)std::memcpy(&value,bytes.data()+offset,4);return value;
    }
    static ai::NativeRaceDriverBody Observe(const car::NativeDrivingVehicle& player) {
        const auto& state=player.State();
        float forward=0;for(unsigned i=0;i<3;++i)forward+=state.velocity[i]*state.body[8+i];
        return {state.body,state.speed,state.airborne,forward<0?-state.speed:state.speed};
    }
    world::RoadNavigationBindings movement_{};
    world::RoadSearchBindings search_{};
    world::WRoadNav navigation_{};
    world::InlineCookieTrail trail_{};
    ai::NativeRaceDriver driver_;
    ai::NativeRacePerformance performance_;
    NativeHumanDriverClock humanClock_;
    ai::NativeRaceDriverTarget target_{};
    bool targetReady_=false;
    ai::NativeRaceDriverTuning tuning_{};
    float accelerationStrength_=0;
    bool prepared_=false,active_=false;
};
} // namespace nfs::race::native
