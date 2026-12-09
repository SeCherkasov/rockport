#pragma once
#include "game/math/precision_arithmetic.h"

namespace nfs::car {
// RBVehicle listener6B7CB0/6B7CD0, Penetrate6B7CE0 and Simulate68BC80.
// This state belongs to the vehicle body, surviving a pose relocation.
class NativeVehiclePenetration {
public:
    unsigned Source() const {return source_;}
    void Set(unsigned source,float seconds) {source_=source;remaining_=seconds;}
    bool Penetrate(float now) {
        if(source_==0)return true;
        lastContact_=now;return false;
    }
    void Advance(float dt,float now) {
        if(source_==0)return;
        math::WithPrecision([&]<class Real>() {
            if(Real(lastContact_)+Real(1.f)<Real(now)) {
                const Real left=Real(remaining_)-Real(dt);
                remaining_=static_cast<float>(left);
                if(left<=Real(0.f)){remaining_=0;source_=0;}
            }
        });
    }
private:
    unsigned source_=0;
    float remaining_=0,lastContact_=0;
};
}
