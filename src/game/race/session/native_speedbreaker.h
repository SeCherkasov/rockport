#pragma once
#include "game/car/vehicles/native_driving_vehicle.h"
#include "game/sim/player/game_breaker.h"
#include "game/sim/quick_game_computation.h"
#include "game/math/precision_arithmetic.h"

namespace nfs::race::native {
// LocalPlayer's real reservoir and QuickGame's time owner share one physical
// vehicle. Driving mass stays authored; the event changes pair-response mass.
class NativeSpeedbreaker {
public:
    explicit NativeSpeedbreaker(car::NativeDrivingVehicle& vehicle):vehicle_(vehicle){}
    void Context(bool cinematic) {
        cinematic_=cinematic;
        const float zero=0;
        if(cinematic_)owner_.Advance(zero,zero,Services(),Events());
    }
    void Toggle() {owner_.Toggle(Services(),Events());}
    void Cancel() {owner_.SetEnabled(0,Events());}
    void Advance(float scaledStep,float realStep) {owner_.Advance(scaledStep,realStep,Services(),Events());}
    float ManageTime(float seconds,float viewTarget) {
        vehicle_.BindGameBreakerCharge(this,[](void* p,float charge){static_cast<NativeSpeedbreaker*>(p)->Charge(charge);});
        viewTarget_=viewTarget;
        const sim::QuickGameTimeServices services{this,
            [](void* p){return static_cast<NativeSpeedbreaker*>(p)->speedOverride_;},
            [](void* p)->void*{return &static_cast<NativeSpeedbreaker*>(p)->owner_;},
            [](void* p){return static_cast<NativeSpeedbreaker*>(p)->viewTarget_;},
            [](void* p){return static_cast<NativeSpeedbreaker*>(p)->localPlayers_>1;},
            [](void* p){return static_cast<NativeSpeedbreaker*>(p)->cinematic_;},
            [](void*,void* player){return static_cast<sim::GameBreakerOwner*>(player)->enabled!=0;}};
        return sim::ManageQuickGameTime(recovering_,seconds,timeScale_,services);
    }
    float TimeScale()const{return timeScale_;}
    float Level()const{return owner_.level;}
    bool Active()const{return owner_.enabled!=0;}
    // QuickGame controls slot4 (6F88E0), shared by the derived table.
    bool RecoveringTime()const{return recovering_!=0;}
    void Charge(float amount) {
        // LocalPlayer controls+4C / AccumulateIntoUnit6F8F60 receives
        // the actual drift fraction*step*.5 from RacerDrift6A9760.
        const float value=math::WithPrecision([&]<class Real>() {
            return math::StoreCalculation32(Real(amount)+Real(owner_.level));
        });
        owner_.level=!(value<1.f)?1.f:value<0?0.f:value;
    }
private:
    car::NativeDrivingVehicle& vehicle_;
    sim::GameBreakerOwner owner_{0,1}; // LocalPlayer construction6FCA30.
    unsigned localPlayers_=1;
    bool cinematic_=false,drainDisabled_=false;
    float rechargeThreshold_=100,rechargeSeconds_=25; // Original901AE8/901AE4.
    float speedOverride_=1,viewTarget_=1,timeScale_=1;
    unsigned char recovering_=0;
    sim::GameBreakerEventSink Events() {
        return {this,[](void* p,unsigned char enabled){
            static_cast<NativeSpeedbreaker*>(p)->vehicle_.SetGameBreaker(enabled!=0);
        }};
    }
    sim::GameBreakerServices Services() {
        return {this,
            [](void* p){return static_cast<NativeSpeedbreaker*>(p)->localPlayers_>1;},
            [](void* p)->void*{return &static_cast<NativeSpeedbreaker*>(p)->vehicle_;},
            [](void* p){return static_cast<NativeSpeedbreaker*>(p)->cinematic_;},
            [](void*,void* vehicle)->void*{return vehicle;},
            [](void*,void* vehicle)->math::Calculation{return static_cast<car::NativeDrivingVehicle*>(vehicle)->State().speedometer;},
            [](void*,void* vehicle,unsigned query){return static_cast<car::NativeDrivingVehicle*>(vehicle)->GameBreakerRejected(query);},
            [](void* p){return static_cast<NativeSpeedbreaker*>(p)->drainDisabled_;},
            [](void* p){return static_cast<NativeSpeedbreaker*>(p)->rechargeThreshold_;},
            [](void* p){return static_cast<NativeSpeedbreaker*>(p)->rechargeSeconds_;}};
    }
};
}
