#include "game/car/damage/damage_gameplay.h"
#include "game/car/physics/rigidbody_motion.h"
#include "game/car/physics/world_collision_numerics.h"
#include "game/math/legacy/rawmath.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/scalar/integer_conversion.h"
#include <bit>
#include <cstring>

namespace nfs::car {
namespace {
template <class Real> float Store(Real value) {
    volatile float saved = value;
    return saved;
}
// PC24 narrows the significand, while x87 retains the exponent. In particular,
// 1/min-subnormal must stay finite until the original F32 store/compare below.
template <class Real> math::Calculation Round(math::Calculation value) {
    return math::RoundCalculation<Real>(value);
}
template <class Real> unsigned Zone(const float* dimensions, const float* contact, const float* normal) {
    const auto depth = Round<Real>(math::Calculation(dimensions[2]) * .5f);
    const auto width = Round<Real>(math::Calculation(dimensions[0]) * .5f);
    if (depth < Real(contact[2])) {
        if (width < Real(contact[0]) && Real(normal[0]) < Real(-.8f))
            return 5;
        if (-width > Real(contact[0]) && Real(normal[0]) > Real(.8f))
            return 4;
        return 0;
    }
    if (-depth > Real(contact[2])) {
        if (width < Real(contact[0]) && Real(normal[0]) < Real(-.8f))
            return 7;
        if (-width > Real(contact[0]) && Real(normal[0]) > Real(.8f))
            return 6;
        return 1;
    }
    const auto height = Round<Real>(math::Calculation(dimensions[1]) * .5f);
    if (height < Real(contact[1]) && Real(normal[1]) < Real(-.8f))
        return 8;
    if (-height > Real(contact[1]) && Real(normal[1]) > Real(.8f))
        return 9;
    return Real(contact[0]) > Real(0) ? 3u : 2u;
}
constexpr unsigned impactKeys[]{0x4867478b, 0xc6c065c5, 0x5b5eef00, 0xa0021482, 0x8f96f68b, 0x5bd74b1b};
constexpr unsigned damageKeys[]{0x5e6906cd, 0xd26da825};
template<class Real>
bool AccumulateHealth(volatile float& health,const DamageParameters& parameters,
                      float ratio,float factor) {
    const float hardness = parameters.hardness;
    if (!(hardness > 0) || !(health < 1.f)) return false;
    const auto inverse = Round<Real>(math::Calculation(1) / hardness);
    const float contribution = Store(Round<Real>(Round<Real>(math::Calculation(ratio) * inverse) * factor));
    const auto limit = Round<Real>(inverse * parameters.threshold);
    if (!(math::Calculation(contribution) > limit)) return false;
    const auto total = Round<Real>(math::Calculation(contribution) + health);
    health = Store(total);
    return total > Real(1);
}
} // namespace
bool DamageIsTotaled(float damage) { return damage >= 1.0f; }
void TotalVehicleDamage(DamageVehicleState& self) {
    if (!(self.totaledDamage < 1.0f))
        return;
    if (self.services->CanDamageZones(self)) {
        self.zoneDamage = (self.zoneDamage & 0xc0000000u) | 0x36db6db6u;
    }
    self.totaledDamage = 1.0f;
    self.services->VehicleDestroyed(self);
}
unsigned ClassifyDamageZone(const float* dimensions, const float* contact, const float* normal) {
    return math::WithPrecision([&]<class Real> { return Zone<Real>(dimensions, contact, normal); });
}
DamageImpactResult ApplyVehicleImpact(DamageVehicleState& self, const DamageImpact& impact) {
    return math::WithPrecision([&]<class Real> {
        DamageImpactResult result;
        auto& services = *self.services;
        const float range = self.parameters->cameraRange;
        if (range > 0 && services.DistanceToCamera((*self.body->state)->position) > range)
            return result;
        if (impact.other != nullptr && services.OtherKind(impact.other) == 2 &&
            services.IgnoreOther(impact.other))
            return result;
        const auto initialScale = Round<Real>(math::Calculation(self.parameters->impactScale) * 1000.0f);
        float scale = Store(initialScale);
        if (!(initialScale > Real(0)))
            return result;
        float dimensions[3], normal[3];
        self.body->CopyDimensions(dimensions);
        std::memcpy(normal, impact.normal, sizeof(normal));
        self.body->TransformWorldPoint(normal, 0);
        result.zone = Zone<Real>(dimensions, impact.contact, normal);
        const float* const factors = services.ZoneFactors(self, result.zone);
        const math::Calculation first = factors[0];
        const float second = factors[1];
        const auto ratio = Round<Real>(math::Calculation(impact.force) / scale);
        scale = Store(ratio);
        const int count = math::IntegerConversion::ToInt32(Round<Real>(ratio * first));
        result.impactSteps = count < 6 ? count : 6;
        result.damageSteps = count < 2 ? count : 2;
        if (AccumulateHealth<Real>(self.totaledDamage,*self.parameters,scale,second))
            services.VehicleDestroyed(self);
        const float time = services.SimulationTime();
        void* const system = services.ZoneSystem(self, result.zone);
        if (system != nullptr) {
            const auto stimulus = [&](unsigned key, int kind = 2) {
                services.Stimulus(system, key, time, self, kind);
            };
            stimulus(0x1ea131b8);
            if (impact.other != nullptr) {
                void* const found = services.OtherInterface(impact.other);
                if (found != nullptr) {
                    stimulus(0x1e3a3751);
                    if (services.OtherAIKind(found) == 2)
                        stimulus(0xe8d20c6b);
                    if (services.OtherIsPlayer(impact.other))
                        stimulus(0xb13e6c7e);
                }
            }
            for (int i = 0; i < result.impactSteps; ++i)
                stimulus(impactKeys[i]);
        }
        if (result.damageSteps > 0 && services.CanDamageZones(self)) {
            const unsigned shift = (result.zone * 3u) & 31u;
            unsigned taken = (self.zoneDamage >> shift) & 7u;
            if (taken < 6 && result.damageSteps > int(taken)) {
                if (system != nullptr)
                    while (int(taken) < result.damageSteps) {
                        services.Stimulus(system, damageKeys[taken], time, self, 2);
                        ++taken;
                    }
                const unsigned current = self.zoneDamage;
                self.zoneDamage = (current & ~(7u << shift)) | ((unsigned(result.damageSteps) & 7u) << shift);
            }
        }
        result.accepted = true;
        return result;
    });
}
DamageImpactResult ApplyMechanicalCopCollision(MechanicalVehicleDamage& self,
        const DamageParameters& parameters,RigidBodyMotion& body,float mass,std::uintptr_t ownerIdentity,
        const WorldCollisionEvent& event,math::Calculation cameraDistance,bool noCarDamage,
        bool otherImmobile,float otherMass) {
    return math::WithPrecision([&]<class Real> {
        DamageImpactResult result;
        const bool front = event.firstIdentity == ownerIdentity;
        if (!front && event.secondIdentity != ownerIdentity) return result;
        const math::Calculation x=event.normalVelocity.values[0],y=event.normalVelocity.values[1],z=event.normalVelocity.values[2];
        const float square=Store(Round<Real>(Round<Real>(Round<Real>(x*x)+Round<Real>(y*y))+Round<Real>(z*z)));
        const auto speed=math::SquareRootRaw(square);
        if (speed < 1.f) return result;
        // 6A8621 -> IRigidBody.slot18/671160 reads the current physical mass.
        float force=Store(Round<Real>(math::Calculation(mass)*event.firstImpact));
        if ((event.flags&7u)==1u) {
            force=event.secondIdentity==ownerIdentity
                ?Store(Round<Real>(Round<Real>(math::Calculation(mass)*event.secondImpact)*2))
                :Store(Round<Real>(math::Calculation(force)+force));
        }
        // Cop Impact69CA30 requires the real DynamicsEntity to be immobile
        // or heavier than rdata8AAC54 (2000), before base Impact69C030.
        if (!otherImmobile && !(otherMass>2000.f)) return result;
        if ((parameters.cameraRange>0 && cameraDistance>parameters.cameraRange) || noCarDamage)
            return result;
        const auto initialScale=Round<Real>(math::Calculation(parameters.impactScale)*1000.f);
        if (!(initialScale>Real(0))) return result;
        const float scale=Store(initialScale);
        float normal[3],dimensions[3];
        for (unsigned i=0;i<3;++i) normal[i]=front?event.normal.values[i]:Store(Real(-1)*event.normal.values[i]);
        body.TransformWorldPoint(normal,0);
        body.CopyDimensions(dimensions);
        const auto& contact=front?event.firstOffset:event.secondOffset;
        result.zone=Zone<Real>(dimensions,contact.values,normal);
        // SlotOf68CAB0 maps zone order onto the authored ten factor pairs.
        constexpr unsigned offsets[]{0x08,0x38,0x18,0x30,0x00,0x48,0x28,0x20,0x40,0x10};
        float factors[2];
        std::memcpy(factors,parameters.unknown+offsets[result.zone],sizeof(factors));
        const auto ratio=Round<Real>(math::Calculation(force)/scale);
        const float savedRatio=Store(ratio);
        const int count=math::IntegerConversion::ToInt32(Round<Real>(ratio*factors[0]));
        result.impactSteps=count<6?count:6;
        result.damageSteps=count<2?count:2;
        AccumulateHealth<Real>(self.totaledDamage,parameters,savedRatio,factors[1]);
        if (result.damageSteps>0) {
            const unsigned shift=(result.zone*3u)&31u;
            const unsigned taken=(self.zoneDamage>>shift)&7u;
            if (taken<6 && result.damageSteps>int(taken))
                self.zoneDamage=(self.zoneDamage&~(7u<<shift))|((unsigned(result.damageSteps)&7u)<<shift);
        }
        result.accepted=true;
        return result;
    });
}
bool ApplyVehicleCollision(DamageVehicleState& self, const WorldCollisionEvent& event) {
    return math::WithPrecision([&]<class Real> {
        const math::Calculation x = event.normalVelocity.values[0], y = event.normalVelocity.values[1],
                                z = event.normalVelocity.values[2];
        const float square =
            Store(Round<Real>(Round<Real>(Round<Real>(x * x) + Round<Real>(y * y)) + Round<Real>(z * z)));
        const auto root = math::SquareRootRaw(square);
        const float speed = Store(root);
        if (root < 1.0f)
            return false;
        const auto wideScale = self.services->CollisionScale(self);
        const float savedScale = Store(wideScale);
        float force = Store(Round<Real>(wideScale * event.firstImpact));
        if ((event.flags & 7u) == 1u) {
            self.services->NotifyCollision(self, std::bit_cast<unsigned>(event.magnitude));
            force =
                event.secondIdentity == self.ownerIdentity
                    ? Store(Round<Real>(Round<Real>(math::Calculation(savedScale) * event.secondImpact) * 2))
                    : Store(Round<Real>(math::Calculation(force) + force));
        }
        const bool front = event.firstIdentity == self.ownerIdentity;
        if (!front && event.secondIdentity != self.ownerIdentity)
            return false;
        float normal[3];
        if (front)
            std::memcpy(normal, event.normal.values, sizeof(normal));
        else
            for (unsigned i = 0; i < 3; ++i)
                normal[i] = Store(Real(event.normal.values[i]) * Real(-1));
        const auto& point = front ? event.firstVelocity : event.secondVelocity;
        std::memcpy(self.collisionPoint, point.words, sizeof(self.collisionPoint));
        void* const other =
            self.services->CollisionRecord(front ? event.secondIdentity : event.firstIdentity);
        const DamageImpact impact{front ? event.firstOffset.values : event.secondOffset.values, normal, force,
                                  speed, other};
        ApplyVehicleImpact(self, impact);
        return true;
    });
}
void SimulateRacerDamage(DamageRacerState& self, const volatile float& elapsed) {
    math::WithPrecision([&]<class Real> {
        if (self.boundVehicleInterface != nullptr)
            for (unsigned i = 0; i < 4; ++i) {
                if (self.blowoutStates[i] != 1 || !(self.blowoutCountdowns[i] > 0))
                    continue;
                const auto remaining = Round<Real>(math::Calculation(self.blowoutCountdowns[i]) - elapsed);
                self.blowoutCountdowns[i] = Store(remaining);
                if (remaining < Real(0)) {
                    self.blowoutStates[i] = 2;
                    self.blowoutCountdowns[i] = 0.0f;
                    self.services->TireBlown(self, i);
                }
            }
        if (self.normalizedCountdown > 0 && self.parameters->countdownRate > 0) {
            const auto part = Round<Real>(math::Calculation(elapsed) / self.parameters->countdownRate);
            if (part < Real(self.normalizedCountdown)) {
                self.normalizedCountdown =
                    Store(Round<Real>(math::Calculation(self.normalizedCountdown) - part));
                return;
            }
        }
        self.normalizedCountdown = 0.0f;
    });
}
} // namespace nfs::car
