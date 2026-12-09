#pragma once
#include "game/car/damage/damage_gameplay.h"
#include "game/car/physics/world_collision_numerics.h"
#include "game/math/calculation.h"
#include <cmath>
#include <utility>
namespace nfs::car {
// DamageDragster69C950: post-solver callback, before the next collision can
// replace either body's velocity. Mechanical health survives motion changes.
template<class CurrentSpeed>
inline bool ApplyDragsterMechanicalCollision(MechanicalVehicleDamage& state,
        std::uintptr_t identity,const WorldCollisionEvent& event,
        CurrentSpeed&& currentSpeed,bool offWorld) {
    if((event.flags&7u)==3u || DamageIsTotaled(state.totaledDamage) || offWorld)return false;
    const auto* velocity=identity==event.firstIdentity&&!(event.flags&8u)?&event.firstVelocity:
        identity==event.secondIdentity&&!(event.flags&0x20u)?&event.secondVelocity:nullptr;
    if(!velocity)return false;
    const float magnitude=math::WithPrecision([&]<class Real>() {
        return float(std::sqrt((Real(velocity->values[0])*velocity->values[0]+
            Real(velocity->values[1])*velocity->values[1])+Real(velocity->values[2])*velocity->values[2]));
    });
    if(!(magnitude>44.703f))return false;
    const auto speed=currentSpeed();
    const bool accepted=math::WithPrecision([&]<class Real>() {
        return Real(magnitude)-Real(speed)>Real(17.8812f);
    });
    if(!accepted)return false;
    // Destroy69C540's mechanical store. Visual zones and event delivery have
    // separate runtime owners, as for the existing mechanical cop damage.
    state.totaledDamage=1.f;
    return true;
}
// Destroy69C540 updates zones only on this accepted destruction and while
// the live visual owner admits it. Mechanical-only callers retain their API.
template<class CurrentSpeed>
inline bool ApplyDragsterDamageCollision(MechanicalVehicleDamage& state,
        std::uintptr_t identity,const WorldCollisionEvent& event,
        CurrentSpeed&& currentSpeed,bool offWorld,bool canDamageVisuals) {
    if(!ApplyDragsterMechanicalCollision(state,identity,event,
            std::forward<CurrentSpeed>(currentSpeed),offWorld))return false;
    if(canDamageVisuals)state.zoneDamage=(state.zoneDamage&0xc0000000u)|0x36db6db6u;
    return true;
}
}
