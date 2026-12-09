#pragma once
#include "game/math/calculation.h"
#include <cstddef>
#include <cstdint>

namespace nfs::car {
struct RigidBodyMotion;
struct WorldCollisionEvent;
struct DamageVehicleState;
struct DamageRacerState;
// Attribute record prefix consumed by 69C030, 68CBB0 and 69C7D0.
struct DamageParameters {
    unsigned char unknown[0x50];
    float countdownRate;
    float threshold;
    float cameraRange;
    float forceDivisor;
    float impactScale;
    float hardness;
};
static_assert(offsetof(DamageParameters, impactScale) == 0x60);
struct DamageImpact {
    const float* contact;
    const float* normal;
    float force;
    float speed;
    void* other;
};
// Object lookup, attributes, event ownership and sequencer dispatch are real
// runtime boundaries. They have no default/no-op implementation here.
// VehicleDestroyed/TireBlown publish deferred events: their later consumers
// run when the runtime drains the queue, rather than during numeric damage.
class DamageGameplayServices {
  public:
    virtual math::Calculation CollisionScale(DamageVehicleState&) = 0;
    virtual void NotifyCollision(DamageVehicleState&, unsigned flags) = 0;
    virtual void* CollisionRecord(std::uintptr_t identity) = 0;
    virtual math::Calculation DistanceToCamera(const float* position) = 0;
    virtual int OtherKind(void*) = 0;
    virtual bool IgnoreOther(void*) = 0;
    virtual const float* ZoneFactors(DamageVehicleState&, unsigned zone) = 0;
    virtual void* ZoneSystem(DamageVehicleState&, unsigned zone) = 0;
    virtual void* OtherInterface(void*) = 0;
    virtual int OtherAIKind(void*) = 0;
    virtual bool OtherIsPlayer(void*) = 0;
    virtual void Stimulus(void* system, unsigned key, float time, DamageVehicleState&, int kind) = 0;
    virtual bool CanDamageZones(DamageVehicleState&) = 0;
    virtual void VehicleDestroyed(DamageVehicleState&) = 0;
    virtual void TireBlown(DamageRacerState&, unsigned wheel) = 0;
    virtual float SimulationTime() = 0;
    virtual ~DamageGameplayServices() = default;
};
struct DamageVehicleState {
    DamageParameters* parameters;
    RigidBodyMotion* body;
    DamageGameplayServices* services;
    std::uintptr_t ownerIdentity;
    volatile float totaledDamage;
    volatile unsigned zoneDamage;
    unsigned collisionPoint[3];
};
struct DamageRacerState : DamageVehicleState {
    void* boundVehicleInterface;
    volatile float normalizedCountdown;
    volatile float blowoutCountdowns[4];
    volatile unsigned char blowoutStates[4];
};
struct DamageImpactResult {
    unsigned zone = 0;
    int impactSteps = 0;
    int damageSteps = 0;
    bool accepted = false;
};
// Persistent mechanical state. Zone visuals and VehicleDestroyed event delivery
// remain with their runtime owners; this kernel never substitutes those events.
struct MechanicalVehicleDamage {
    volatile float totaledDamage = 0;
    unsigned zoneDamage = 0;
};
DamageImpactResult ApplyMechanicalCopCollision(MechanicalVehicleDamage&,
    const DamageParameters&,RigidBodyMotion&,float physicalMass,std::uintptr_t ownerIdentity,
    const WorldCollisionEvent&,math::Calculation cameraDistance,bool noCarDamage,
    bool otherImmobile,float otherMass);
bool DamageIsTotaled(float);
// 0x0069C540: explicit gameplay destruction, distinct from object teardown.
void TotalVehicleDamage(DamageVehicleState&);
unsigned ClassifyDamageZone(const float* dimensions, const float* contact, const float* normal);
DamageImpactResult ApplyVehicleImpact(DamageVehicleState&, const DamageImpact&);
bool ApplyVehicleCollision(DamageVehicleState&, const WorldCollisionEvent&);
void SimulateRacerDamage(DamageRacerState&, const volatile float& elapsed);
} // namespace nfs::car
