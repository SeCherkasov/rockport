#pragma once

#include "game/car/physics/collision_frame.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/scalar/interval.h"

namespace nfs::car {
// RBVehicle::ModifyCollisionMoment68BD60, after the policy diagonal copy.
// IRigidBody slot98 returns state+90: the forward row, not the up row.
inline void ModifyVehicleWorldContact(bool player,const float normal[3],
                                      const float forward[3],const float velocity[3],
                                      CollisionFrame& frame) {
    if(!player) {
        const float centre[]{frame.localCenter[0],0.f,frame.localCenter[2]};
        frame.SetLocalCenter(centre);
        return;
    }
    math::WithPrecision([&]<class Real>() {
        const Real facing=-((Real(normal[2])*forward[2]+Real(normal[1])*forward[1])+
                            Real(normal[0])*forward[0]);
        const float facingSlot=facing;
        if(facing>=Real(-1.f)) {
            const float against=-((Real(normal[2])*velocity[2]+Real(normal[1])*velocity[1])+
                                  Real(normal[0])*velocity[0]);
            const float ramp=math::ScalarInterval{0.f,5.f}.ClampedPosition(against);
            const Real product=Real(math::ScalarInterval{-1.f,1.f}.ClampedPosition(facingSlot))*ramp;
            const float inertia[]{frame.inertiaScale[0],
                float((Real(8.f)*product+Real(1.f))*frame.inertiaScale[1]),frame.inertiaScale[2]};
            frame.responseWeight=product*Real(0.f);
            frame.SetInertiaScale(inertia);
        }
        const float centre[]{frame.localCenter[0],float(Real(frame.localCenter[1])*Real(0.f)),frame.localCenter[2]};
        frame.SetLocalCenter(centre);
    });
}
} // namespace nfs::car
