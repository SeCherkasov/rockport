#pragma once
#include "game/math/precision_arithmetic.h"

namespace nfs::car {
// PVehicle::OnTaskFX6703B0. Brake demand is the physical control record's
// +18 field after direction assistance, and reverse is transmission gear0.
struct NativeVehicleLightState {
    float brakeTime=0;
    unsigned flags=0;
    void Step(float seconds,float brake,bool player,bool reverse) {
        const bool active=brake>0;
        bool on=active;
        if(!player){
            brakeTime=active?math::WithPrecision([&]<class Real>(){
                return math::StoreCalculation32(Real(seconds)+Real(brakeTime));
            }):0.f;
            on=brakeTime>.5f;
        }
        flags=(flags&~0xf8u)|(on?0x38u:0u)|(reverse?0xc0u:0u);
    }
};
}
