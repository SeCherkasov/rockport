#include "game/ai/racing/race_drive_policy.h"
#include "game/math/native_transcendentals.h"
#include "game/math/scalar/power.h"
#include "game/math/scalar/interval.h"
#include <bit>

namespace nfs::ai {
namespace {
template <class Real> struct DriveKernel {
    static float Store(Real value) {
        volatile float home = static_cast<float>(value);
        return home;
    }
    static Real Number(float value) { return static_cast<Real>(value); }
    static float Measure(RaceDriveState& s, float speed, float potential, const volatile float& dt) {
        const Real difference = Number(speed) - Number(s.lastSpeed);
        s.lastSpeed = speed;
        const float acceleration = Store(difference / Number(dt));
        s.lastAcceleration = acceleration;
        if (acceleration < 0 && s.speedLimit < s.potentialSpeed && s.speedLimit > speed) {
            Real delta = Number(acceleration) + Number(potential);
            if (!(delta < 0))
                delta = 0;
            s.speedLimit = Store(delta * Number(dt) + Number(s.speedLimit));
        }
        return acceleration;
    }
    static void Ramp(RaceDriveState& s, float skill, float acceleration, float potential,
                     const volatile float& dt) {
        if (!(s.speedLimit < s.potentialSpeed))
            return;
        const float limit = s.speedLimit;
        const float cap = s.potentialSpeed;
        const float bound = math::InverseLerp_401ae0(limit, 0.0f, cap);
        const Real exponent = Number(skill) * Real(0.5) + Real(1.5);
        const math::Calculation powered = math::Power(bound, exponent);
        // Power publishes binary64 even in PC24. The following multiply is
        // the first operation that rounds its reply to the selected width.
        const Real scaled = Real(powered * math::Calculation(acceleration));
        Real delta = Number(potential) - scaled;
        if (!(delta < Number(potential)))
            delta = Number(potential);
        if (Real(0) > delta)
            delta = 0;
        s.speedLimit = Store(delta * Number(dt) + Number(s.speedLimit));
    }
    static void Limit(RaceDriveState& s, float speed, const volatile float& dt, unsigned char staging,
                      float unstageSpeed) {
        if (staging)
            s.unstageTime = 2.5f;
        else if (s.unstageTime > 0 && speed > unstageSpeed) {
            Real remaining = Number(s.unstageTime) - Number(dt);
            s.unstageTime = Store(remaining);
            if (!(remaining > 0))
                remaining = 0;
            s.unstageTime = Store(remaining);
        }
        const float cap = s.potentialSpeed;
        const float limit = s.speedLimit;
        Real result = limit < cap ? Number(limit) : Number(cap);
        // The unordered branch retains the cap, like AH5 parity in 0x428E69.
        if (Real(0) > result)
            result = 0;
        s.speedLimit = Store(result);
    }
    static void Evaluate(RaceDriveFrame& f, float curvature, RaceDriveState& s, const RaceDriveSource& r) {
        f.skill = Store(Real(r.skill(r.context)));
        s.potentialSpeed = Store(Real(r.potentialSpeed(r.context, curvature, f.skill, f.drag)));
        f.speed = Store(Real(r.vehicleSpeed(r.context)));
        const float capacity = Store(Real(r.capacity(r.context)));
        f.wasNos = r.inputNos(r.context) != 0 && capacity > 0;
        const float limit = s.speedLimit;
        const float fastest = f.speed > limit ? f.speed : limit;
        f.potentialAcceleration =
            Store(Real(r.potentialAcceleration(r.context, fastest, f.skill, f.wasNos, f.drag)));
    }
    static void Publish(RaceDriveFrame& f, const volatile float& dt, RaceDriveState& s,
                        const RaceDriveSource& r, const RaceDriveTuning& t) {
        const float acceleration = Measure(s, f.speed, f.potentialAcceleration, dt);
        Ramp(s, f.skill, acceleration, f.potentialAcceleration, dt);
        Limit(s, f.speed, dt, f.staging, t.unstageSpeed);
        float target[3];
        __builtin_memcpy(target, f.occluded, sizeof target);
        if (f.staging) {
            s.speedLimit =
                Store((Number(f.skill) * Real(0.5)) * Number(t.stagingConversion) + Number(t.stagingBase));
            __builtin_memcpy(target, f.navPosition, sizeof target);
        }
        unsigned speed = f.stop ? 0 : std::bit_cast<unsigned>(float(s.speedLimit));
        s.turningAround = 0;
        const math::Calculation forwardSpeed = r.bodySpeed(r.context);
        if (forwardSpeed > t.turnSpeed && r.engaged(r.context)) {
            float offset[3];
            for (int i = 0; i != 3; ++i)
                offset[i] = Store(Number(target[i]) - Number(f.carPosition[i]));
            const float* forward = r.forward(r.context);
            const float along =
                Store((Number(offset[2]) * Number(forward[2]) + Number(offset[1]) * Number(forward[1])) +
                      Number(offset[0]) * Number(forward[0]));
            const float square =
                Store((Number(offset[2]) * Number(offset[2]) + Number(offset[1]) * Number(offset[1])) +
                      Number(offset[0]) * Number(offset[0]));
            const float length = Store(Real(nfs::SquareRoot(square)));
            const Real currentSpeed = Real(r.bodySpeed(r.context));
            const Real span = (currentSpeed * Number(length)) * Number(std::bit_cast<float>(0xbe99999au));
            if (span > Number(along)) {
                __builtin_memcpy(target, r.turnPosition(r.context), sizeof target);
                speed = 0;
                s.turningAround = 1;
            }
        }
        r.target(r.context, target);
        r.speed(r.context, speed);
        s.driveSpeedWord = speed;
        const unsigned controlHigh = speed & 0xffffff00u;
        const float potential = Store(Real(r.potentialNos(r.context, f.speed, f.wasNos, f.skill)));
        unsigned char want = 0;
        if (!s.turningAround && !f.stop && !f.staging && potential > 0 && !r.disablesNos(r.context)) {
            const float scale = Store(Real(r.nosScale(r.context, f.skill)));
            const unsigned char trap = r.speedTrap(r.context, f.speed, f.skill, potential, f.wasNos);
            Real expanded = Number(scale);
            if (trap)
                expanded += Real(1);
            const float speedGap = Store((Number(s.potentialSpeed) - Number(f.speed)) * expanded);
            const float accelerationGap =
                Store((Number(f.potentialAcceleration) - Number(acceleration)) * expanded);
            if (!f.wasNos) {
                const Real cooldown = -(Number(f.skill) * Number(t.cooldownSlope) + Real(20));
                if (cooldown > Number(s.nosTime) && !r.occluded(r.context) && speedGap > 15 &&
                    Number(f.potentialAcceleration) * Real(0.5) < Number(accelerationGap))
                    want = 1;
            } else {
                const Real duration = Number(f.skill) * Real(2) + Real(2);
                want = !(duration < Number(s.nosTime)) ||
                       (!(speedGap < 5) &&
                        !(Number(f.potentialAcceleration) * Number(t.nosFraction) > Number(accelerationGap)));
            }
        }
        Real timer;
        if (want) {
            timer = Number(dt) + Number(s.nosTime);
            if (!(timer > 0))
                timer = 0;
        } else {
            timer = Number(s.nosTime) - Number(dt);
            if (!(timer < 0))
                timer = 0;
        }
        void* const input = r.captureInput(r.context);
        s.nosTime = Store(timer);
        r.nos(input, controlHigh | want);
        r.mode(r.context, 7);
    }
};
} // namespace
float MeasureRaceAcceleration(RaceDriveState& s, float speed, float potential, const volatile float& dt) {
    return math::WithPrecision(
        [&]<class Real> { return DriveKernel<Real>::Measure(s, speed, potential, dt); });
}
void RampRaceSpeed(RaceDriveState& s, float skill, float acceleration, float potential,
                   const volatile float& dt) {
    math::WithPrecision([&]<class Real> { DriveKernel<Real>::Ramp(s, skill, acceleration, potential, dt); });
}
void LimitRaceSpeed(RaceDriveState& s, float speed, const volatile float& dt, unsigned char staging,
                    float speedThreshold) {
    math::WithPrecision([&]<class Real> { DriveKernel<Real>::Limit(s, speed, dt, staging, speedThreshold); });
}
void EvaluateRaceDrive(RaceDriveFrame& f, float curvature, RaceDriveState& s, const RaceDriveSource& r) {
    math::WithPrecision([&]<class Real> { DriveKernel<Real>::Evaluate(f, curvature, s, r); });
}
void PublishRaceDrive(RaceDriveFrame& f, const volatile float& dt, RaceDriveState& s,
                      const RaceDriveSource& r, const RaceDriveTuning& t) {
    math::WithPrecision([&]<class Real> { DriveKernel<Real>::Publish(f, dt, s, r, t); });
}
} // namespace nfs::ai
