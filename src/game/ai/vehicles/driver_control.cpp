#include "game/math/native_exponent.h"
#include "game/ai/vehicles/driver_control.h"
#include "game/math/vectors/vector_normalization.h"
#include "game/math/vectors/vector_products.h"
#include "game/math/scalar/inverse_trigonometry.h"
#include <bit>
#include <cmath>
#include <type_traits>
namespace nfs::ai {
namespace {
float Float(unsigned bits) { return std::bit_cast<float>(bits); }
unsigned Bits(float value) { return std::bit_cast<unsigned>(value); }
VehicleControlTail Pedal(bool brake, const VehicleDriverSource& r) {
    void* const controls = r.controls(r.context);
    return brake ? r.brakeSlot(controls) : r.gasSlot(controls);
}
bool Synchronize(bool reversing, const VehicleDriverSource& r) {
    if (!r.gear(r.context))
        return false;
    void* const vehicle = r.vehicle(r.context);
    void* state = r.state(vehicle);
    if (r.stateKind(state) != 1)
        return false;
    state = r.state(vehicle);
    const unsigned char engaged = r.stateEngaged(state);
    void* gear = r.gear(r.context);
    const bool settled = r.gearKind(gear) == 1;
    if ((static_cast<unsigned char>(settled) ^ engaged) != 0) {
        const unsigned wanted = engaged ? 1 : (reversing ? 0 : 2);
        gear = r.gear(r.context);
        r.setGear(gear, wanted);
    }
    return engaged;
}
template <class Real> struct DriverKernel {
    static float Store(Real value) {
        volatile float home = static_cast<float>(value);
        return home;
    }
    static VehicleControlTail Expiry(const volatile unsigned& elapsed, const VehicleDriverState& s,
                                     const VehicleDriverSource& r) {
        if (!(Float(s.reverseTimer) > 0))
            return {};
        const Real timer = Real(Float(s.reverseTimer)) - Real(Float(elapsed));
        s.reverseTimer = Bits(Store(timer));
        if (!(timer <= 0))
            return {};
        void* const gear = r.gear(r.context);
        s.reverseTimer = 0;
        s.turning = 0;
        if (!gear || !r.reversing(gear))
            return {};
        return r.gearSlot(r.gear(r.context));
    }
    static VehicleControlTail Pedals(const VehicleDriverState& s, const VehicleDriverSource& r) {
        if (!(s.channels & 2))
            return {};
        void* controls = r.controls(r.context);
        if (!controls)
            return {};
        r.gas(controls, 0);
        r.brake(r.controls(r.context), 0);
        r.handbrake(r.controls(r.context), 0);
        r.auxiliary(r.controls(r.context), 0);
        void* const gear = r.gear(r.context);
        const bool reversing = gear && r.reversing(gear);
        if (Synchronize(reversing, r))
            return {};
        void* const vehicle = r.vehicle(r.context);
        void* const state = r.state(vehicle);
        const float speed = Store(Real(r.stateSpeed(state)));
        const float target = Float(s.targetSpeed);
        if (!s.reverseSelection && s.turning) {
            r.gas(r.controls(r.context), Bits(1));
            return r.handbrakeSlot(r.controls(r.context));
        }
        r.pulse(r.controls(r.context));
        if (target < 0.5f)
            return Pedal(true, r);
        if (reversing)
            return Pedal(speed > 1, r);
        if (speed < -1)
            return Pedal(true, r);
        if (!(target < speed))
            return Pedal(false, r);
        const float difference = Store(Real(target) - Real(speed));
        if (std::fabs(difference) > 2.5f || target < 5)
            return Pedal(true, r);
        return {};
    }
    static void Reverse(const VehicleDriverState& s, const VehicleDriverSource& r,
                        const VehicleDriverTuning& tuning) {
        if (!(s.channels & 4))
            return;
        void* const vehicle = r.vehicle(r.context);
        if (r.player(vehicle))
            return;
        void* const gear = r.gear(r.context);
        if (!gear)
            return;
        if (!r.reversing(gear)) {
            void* const state = r.state(vehicle);
            if (r.stateSpeed(state) >= 15) {
                s.reverseSelection = 0;
                return;
            }
        }
        void* target = r.target(r.context);
        s.reverseSelection = 1;
        const float* point = r.position(target);
        float direction[3];
        for (int i = 0; i != 3; ++i)
            direction[i] = Store(Real(s.destination[i]) - Real(point[i]));
        math::NormaliseIntoGated(direction, direction);
        target = r.target(r.context);
        const float* const matrix = r.matrix(target);
        // The gear pointer/table is captured between the Y and Z products.
        const Real y = Real(direction[1]) * Real(matrix[9]);
        void* const heldGear = r.gear(r.context);
        const float dot =
            Store((y + Real(direction[2]) * Real(matrix[10])) + Real(direction[0]) * Real(matrix[8]));
        const bool reversing = r.reversing(heldGear);
        if (reversing && dot > 0) {
            r.setGear(r.gear(r.context), 2);
            return;
        }
        void* const current = r.gear(r.context);
        if (!r.reversing(current) && dot < tuning.reverseDot)
            r.setGear(r.gear(r.context), 0);
    }
    static void Steering(const VehicleDriverState& s, const VehicleDriverSource& r,
                         const VehicleDriverTuning& tuning) {
        if (!(s.channels & 1))
            return;
        void* controls = r.controls(r.context);
        if (!controls)
            return;
        r.steering(controls, 0);
        r.auxiliary(r.controls(r.context), 0);
        void* const vehicle = r.vehicle(r.context);
        void* const body = r.body(vehicle);
        const math::Calculation speed = r.bodySpeed(body);
        if (Float(s.targetSpeed) == 0 && speed < 1)
            return;
        void* const navVehicle = r.vehicle(r.context);
        void* const state = r.state(navVehicle);
        if (r.stateKind(state) == 1) {
            void* const nav = r.navigation(navVehicle);
            r.updateOcclusion(nav);
            const void* const table = r.vehicleTable(navVehicle);
            const float* const point = r.occludedPosition(nav);
            r.setPoint(navVehicle, table, point);
        }
        void* target = r.target(r.context);
        const float* const point = r.position(target);
        float toward[3]{Store(Real(s.destination[0]) - Real(point[0])), 0,
                        Store(Real(s.destination[2]) - Real(point[2]))};
        math::NormaliseIntoGated(toward, toward);
        target = r.target(r.context);
        const float* const matrix = r.matrix(target);
        float forward[3]{matrix[8], matrix[9], matrix[10]};
        forward[1] = 0;
        math::NormaliseIntoGated(forward, forward);
        float cross[3];
        math::UMath_Cross(forward, toward, cross);
        const float sine = !(cross[1] < 1) ? 1 : (-1 > cross[1] ? -1 : cross[1]);
        void* const rate = r.rate(r.context);
        const float angle = Store(Real(math::ArcSine(sine)));
        const math::Calculation period = r.period(rate);
        Real span;
        int spanExponent = 0;
        bool scaled = false;
        if constexpr (std::is_same_v<Real, float>) {
            if (std::isfinite(period) && period != 0 &&
                (std::fabs(period) < 0x1p-100 || std::fabs(period) > 0x1p100)) {
                // Retain PC24's exponent range until the final angle store.
                const math::Calculation unit = ::nfs::math::NativeFrexp(period, &spanExponent);
                span = Real(unit * math::Calculation(tuning.radiansPerTurn));
                scaled = true;
            }
        }
        if (!scaled)
            span = Real(period * math::Calculation(tuning.radiansPerTurn));
        void* const heldGear = r.gear(r.context);
        math::Calculation turn;
        if (scaled && angle != 0) {
            int angleExponent;
            const float unitAngle = ::nfs::math::NativeFrexp(angle, &angleExponent);
            const Real quotient = Real(unitAngle) / span;
            turn = ::nfs::math::NativeScalbn(math::Calculation(quotient), angleExponent - spanExponent);
        } else
            turn = Real(angle) / span;
        s.turning = 0;
        volatile float angleHome = static_cast<float>(turn);
        const float roundedTurn = angleHome;
        Real wanted;
        if (heldGear && r.reversing(heldGear))
            wanted = Real(roundedTurn) * Real(-1);
        else {
            const Real dot = (Real(forward[2]) * Real(toward[2]) + Real(forward[0]) * Real(toward[0])) +
                             Real(forward[1]) * Real(toward[1]);
            if (dot < Real(tuning.awayDot)) {
                wanted = !(roundedTurn < 0) ? 1 : -1;
                s.turning = 1;
            } else {
                void* const evidence = r.pulse(r.controls(r.context));
                const volatile float observed = r.evidence(evidence);
                (void)observed;
                wanted = Real(roundedTurn);
            }
        }
        unsigned result;
        if (!(wanted < 1))
            result = Bits(1);
        else {
            const unsigned rounded = Bits(Store(wanted));
            result = Real(-1) > wanted ? Bits(-1) : rounded;
        }
        r.steering(r.controls(r.context), result);
    }
};
} // namespace
VehicleControlTail SelectVehiclePedalOutput(const VehicleDriverState& state,
                                            const VehicleDriverSource& source) {
    return math::WithPrecision([&]<class Real> { return DriverKernel<Real>::Pedals(state, source); });
}
void PublishVehiclePedalOutput(volatile unsigned& incoming, const VehicleDriverState& state,
                               const VehicleDriverSource& source) {
    const auto tail = SelectVehiclePedalOutput(state, source);
    if (tail.receiver) {
        incoming = 0x3f800000u;
        (*tail.slot)(tail.receiver, incoming);
    }
}
VehicleControlTail SelectVehicleReverseExpiry(const volatile unsigned& elapsed,
                                              const VehicleDriverState& state,
                                              const VehicleDriverSource& source) {
    return math::WithPrecision(
        [&]<class Real> { return DriverKernel<Real>::Expiry(elapsed, state, source); });
}
void PublishVehicleReverseExpiry(volatile unsigned& elapsed, const VehicleDriverState& state,
                                 const VehicleDriverSource& source) {
    const auto tail = SelectVehicleReverseExpiry(elapsed, state, source);
    if (tail.receiver) {
        elapsed = 2;
        (*tail.slot)(tail.receiver, elapsed);
    }
}
void UpdateVehicleReverseSelection(const VehicleDriverState& state, const VehicleDriverSource& source,
                                   const VehicleDriverTuning& tuning) {
    math::WithPrecision([&]<class Real> { DriverKernel<Real>::Reverse(state, source, tuning); });
}
void UpdateVehicleSteering(const VehicleDriverState& state, const VehicleDriverSource& source,
                           const VehicleDriverTuning& tuning) {
    math::WithPrecision([&]<class Real> { DriverKernel<Real>::Steering(state, source, tuning); });
}
} // namespace nfs::ai
