#include "game/audio/controllers/physics_sound_computation.h"
#include "game/audio/controllers/physics_sound_gear_level.h"
#include "game/audio/controllers/physics_sound_velocity_levels.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/native_transcendentals.h"
#include "game/math/scalar/integer_conversion.h"
#include <bit>
#include <cmath>
#include <cstring>
namespace nfs::audio {
namespace {
using Wide = math::Calculation;
template<class Real> Wide Round(Wide value) { return math::RoundCalculation<Real>(value); }
float Store(Wide value) { volatile float saved = value; return saved; }
unsigned Bits(const float& value) { return std::bit_cast<unsigned>(value); }
void Copy(float& destination, const float& source) { std::memcpy(&destination, &source, 4); }
int Saturate(int value) { return value < 0 ? 0 : value > 0x7fff ? 0x7fff : value; }
template<class Real> Wide TorqueCurve(float t, const void* control) {
    const auto read = [&](unsigned offset) {
        float value;
        std::memcpy(&value, static_cast<const unsigned char*>(control) + offset, 4);
        return Wide(value);
    };
    const auto u = Round<Real>(Wide(1) - t);
    auto middle = Round<Real>(Round<Real>(u * read(0x14)) + Round<Real>(Wide(t) * read(0x24)));
    middle = Round<Real>(Round<Real>(Round<Real>(middle * u) * t) * 3.0f);
    const auto first = Round<Real>(Round<Real>(Round<Real>(u * u) * u) * read(4));
    const auto last = Round<Real>(Round<Real>(Round<Real>(Wide(t) * t) * t) * read(0x34));
    return Round<Real>(Round<Real>(middle + first) + last);
}
}
math::Calculation PhysicsSoundVelocityMph(const PhysicsSoundTelemetry& source) {
    return math::WithPrecision([&]<class Real> { return PhysicsSoundVelocity<Real>(source); });
}
void UpdatePhysicsSound(PhysicsSoundRuntime& self, volatile unsigned& stepWord) {
    math::WithPrecision([&]<class Real> {
        auto& services = *self.services;
        self.previousSurface = self.surface;
        self.surface = services.Telemetry().surface;
        Copy(self.previousSlip, self.slip);
        const auto& source = services.Telemetry();
        Wide next;
        if (source.wheelMode != 2) next = Round<Real>(Wide(source.physicalSlip) * 100.0f);
        else {
            const float sample = Store(Round<Real>(Wide(source.wheelSample) - self.previousWheelSample));
            self.wheelAverage.Record(Bits(sample));
            Copy(self.previousWheelSample, services.Telemetry().wheelSample);
            self.wheelAverage.Recalculate();
            if (self.wheelAverage.mean > -1.0f && self.slipTimer < 0.0f) {
                const auto upper = Round<Real>(Wide(self.slip) + 50.0f);
                if (Wide(100.0f) > upper) next = upper;
                else {
                    const auto lower = Round<Real>(Wide(self.slip) - 50.0f);
                    next = Wide(100.0f) < lower ? lower : Wide(100.0f);
                }
            } else {
                if (self.wheelAverage.mean < 0.0f) self.slipTimer = .5f;
                self.slipTimer = Store(Round<Real>(Wide(self.slipTimer) - std::bit_cast<float>(unsigned(stepWord))));
                const auto upper = Round<Real>(Wide(self.slip) + 50.0f);
                if (Wide(0) > upper) next = upper;
                else {
                    const auto lower = Round<Real>(Wide(self.slip) - 50.0f);
                    next = Wide(0) < lower ? lower : Wide(0);
                }
            }
        }
        self.slip = Store(next);
        if (self.slip > 30.0f) {
            if (self.sliding == 0) {
                self.sliding = 1;
                self.slideStartedAt = services.Output().clock;
            }
        } else if (self.sliding != 0) {
            self.sliding = 0;
            self.slideStoppedAt = services.Output().clock;
        }
        const float held = self.followedSlip, current = self.slip;
        const auto upper = Round<Real>(Wide(held) + 100.0f);
        next = current;
        if (Wide(current) > upper) next = upper;
        else {
            const auto lower = Round<Real>(Wide(held) - 100.0f);
            if (Wide(current) < lower) next = lower;
        }
        self.followedSlip = Store(next);
        const float torque = services.Telemetry().torque;
        float shaped = torque;
        if (services.OwnerKind() == 2) {
            self.torqueSpline = services.TorqueSpline();
            if (self.torqueSpline != nullptr) shaped = Store(TorqueCurve<Real>(torque, self.torqueSpline));
        }
        self.torqueLevel = Store(Round<Real>(Round<Real>(Wide(shaped) * 9000.0f) + 1000.0f));
        auto& script = services.Scripts();
        if (script.CinematicActive()) {
            if (script.CinematicFeedAvailable()) {
                StepPhysicsSoundScript(self, Store(script.CinematicPosition()), 0);
                return;
            }
        } else if (script.OverrideEnabled() && services.OwnerKind() == 3) {
            StepPhysicsSoundScript(self, 0, std::bit_cast<float>(unsigned(stepWord)));
            return;
        }
        Copy(services.Output().torque, self.followedSlip);
        Copy(services.Output().rpm, self.torqueLevel);
        stepWord = self.sliding;
        services.Output().sliding = self.sliding != 0;
        services.Output().surface = self.surface;
        Copy(services.Output().slip, self.slip);
    });
}
int PackPhysicsSoundMeasures(PhysicsSoundRuntime& self) {
    return math::WithPrecision([&]<class Real> {
        struct VelocityContext {
            PhysicsSoundRuntime& state;
            const PhysicsSoundTelemetry& Telemetry(){return state.services->Telemetry();}
            void Publish(unsigned slot,int value){state.measures[slot]=value;}
        } context{self};
        PackPhysicsSoundVelocity(context);
        const auto offset = Round<Real>(Wide(10000.0f) - self.services->Output().rpm);
        const auto level = Round<Real>(Round<Real>(offset * std::bit_cast<float>(0x38e90453u)) * 32767.0f);
        self.measures[4] = Saturate(math::IntegerConversion::ToInt32(level));
        self.measures[10] = self.sliding != 0 ? 0x7fff : 0;
        const auto& record = self.services->Telemetry();
        int count = 0;
        for (bool grounded : record.grounded) if (grounded) ++count;
        self.measures[5] = math::IntegerConversion::ToInt32(Round<Real>(Wide(count) * 32767.0f));
        const int wanted = PhysicsSoundGearLevel(self.measures[6], self.services->Output().gear);
        self.measures[6] = wanted;
        self.measures[8] = 0;
        self.measures[7] = 0;
        return wanted;
    });
}
}
