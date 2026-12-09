#pragma once
#include "game/car/vehicles/native_driving_vehicle.h"
#include "game/world/collision/world_queries.h"
#include "game/math/calculation.h"
#include <algorithm>
#include <array>
namespace nfs::math {Calculation UMath_Normalize(float*);}
namespace nfs::ai {
// CanSeeTarget4170D0 retains a hidden target only until its first failed
// sighting. The short occlusion grace tests movement from the last real hit.
struct NativeHelicopterSight {
    std::array<float,3> lastSeen{};
    bool hiddenLatch=false;
    float clock=.25f,age=99;
    bool Observe(const car::DrivingState& aircraft,const car::DrivingState& target,
                 bool hidden,bool tunnel,float range,const world::WorldQueryScene& scene) {
        if(hidden&&hiddenLatch)return false;
        hiddenLatch=false;
        if(range<0)range=250;
        float direction[3];
        math::WithPrecision([&]<class Real>{for(unsigned i=0;i<3;++i)direction[i]=Real(target.body[12+i])-aircraft.body[12+i];});
        const auto distance=math::UMath_Normalize(direction);
        const float roundedDistance=float(distance);
        const auto failed=[&] {
            if(hidden){hiddenLatch=true;return false;}
            if(!(150.f>roundedDistance))return false;
            return math::WithPrecision([&]<class Real>{
                const Real x=Real(target.body[12])-lastSeen[0],y=Real(target.body[13])-lastSeen[1],z=Real(target.body[14])-lastSeen[2];
                return x*x+y*y+z*z<400.f;
            });
        };
        if(!(distance<=75.f)) {
            if(!(roundedDistance<range))return failed();
            const auto dot=math::WithPrecision([&]<class Real>()->math::Calculation{
                return Real(aircraft.body[10])*direction[2]+Real(aircraft.body[9])*direction[1]+Real(direction[0])*aircraft.body[8];
            });
            if(!(dot>0))return failed();
        }
        // 4171F2 captures the real ray before checking main-view tunnel flags.
        const float ray[]{aircraft.body[12],aircraft.body[13],aircraft.body[14],1,
            target.body[12],float(math::Calculation(target.body[13])+1.f),target.body[14],1};
        if(tunnel)return failed();
        world::CollisionContact hit{};
        if(world::CheckWorldSegment(scene,0,ray,hit,3))return failed();
        std::copy_n(target.body.data()+12,3,lastSeen.begin());return true;
    }
    void Advance(float dt,const car::DrivingState& aircraft,const car::DrivingState& target,
                 bool hidden,bool tunnel,float range,const world::WorldQueryScene& scene) {
        age=float(math::Calculation(age)+dt);
        const auto elapsed=math::Calculation(clock)+dt;
        if(elapsed>=.25f) {
            clock=float(elapsed-.25f);
            if(Observe(aircraft,target,hidden,tunnel,range,scene))age=-.25f;
        }else clock=float(elapsed);
    }
};
}
