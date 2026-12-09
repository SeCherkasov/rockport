#pragma once
#include "game/car/damage/damage_gameplay.h"
namespace nfs::car {
struct DamageVehicle : DamageVehicleState {
    unsigned IsTotaled() const volatile;
    void Total();
    bool OnCollision(const WorldCollisionEvent&);
    DamageImpactResult OnImpact(const DamageImpact&);
};
struct DamageRacer : DamageRacerState {
    unsigned OnTaskSimulate(float elapsed);
    unsigned GetTireState(unsigned index) const;
    unsigned CountBlownTires() const;
    unsigned IsTotaled() const volatile;
    void Total();
    bool OnCollision(const WorldCollisionEvent&);
    DamageImpactResult OnImpact(const DamageImpact&);
};
} // namespace nfs::car
