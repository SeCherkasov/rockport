#include "game/car/suspension/racer_steering_arithmetic.h"
#if defined(__x86_64__)
#include "game/car/physics/rigidbody.h"
#include "game/car/physics/body_vector_words.h"
namespace nfs::car {
namespace {
void PublishBodySpin(void* object, const void* vector) {
    auto& adapter = *static_cast<RacerSteeringBody*>(object);
    WriteBodyVectorWords(ReadCurrentBodyState(adapter.body->state).angularRate, static_cast<const unsigned*>(vector));
}
const RacerSteeringSpinTable bodySpinTable{PublishBodySpin};
}
RacerSteeringBody::RacerSteeringBody(RigidBody& owner) : table(&bodySpinTable), body(&owner) {}
math::Calculation RacerSteeringContext::CalculateSteeringSpeedEntry(void* self, const void* state) {
    RacerSteeringInput input;
    input.state = const_cast<ChassisState*>(static_cast<const ChassisState*>(state));
    return static_cast<RacerSteeringContext*>(self)->CalculateSteeringSpeed(input);
}
math::Calculation RacerSteeringContext::HumanSteeringEntry(void* self, void* state) {
    RacerSteeringInput input;
    input.state = static_cast<ChassisState*>(state);
    return static_cast<RacerSteeringContext*>(self)->DoHumanSteering(input);
}
math::Calculation RacerSteeringContext::MaximumSteeringEntry(void* self, const void* state, int kind) {
    RacerSteeringRangeArguments input;
    input.state = const_cast<ChassisState*>(static_cast<const ChassisState*>(state));
    input.driverKind = kind;
    return static_cast<RacerSteeringContext*>(self)->CalculateMaximumSteering(input);
}
void PrepareRacerWheelSteering(RacerSteeringContext& self, ChassisState& state, float* first, float* second) {
    RacerSteeringArguments input;
    input.state = &state;
    input.first = reinterpret_cast<volatile unsigned*>(first);
    input.second = reinterpret_cast<volatile unsigned*>(second);
    self.Steer(input);
}
void TuneRacerWheelParameters(RacerSteeringContext& self, const ChassisState& state) {
    self.TuneWheelParameters(state);
}
void RacerSteeringContext::UpdateDrift(const ChassisState& state) { UpdateRacerDrift(*drift, state); }
namespace racer_detail {
math::Calculation ShapedOffset(const RacerSteeringContext& self, float magnitude, float gate, float position,
                               float scale, float extra) {
    return math::WithPrecision([&]<class Real>() -> math::Calculation {
        const auto& tuning = *self.shaping;
        const Real base = std::fabs(static_cast<math::Calculation>(extra)) + Real(1);
        const Real amount = std::fabs(static_cast<math::Calculation>(magnitude));
        if (gate > tuning.gate && amount < static_cast<Real>(tuning.magnitudeDegrees) * .017453292f)
            return base;
        const Real span = (static_cast<Real>(position) - tuning.lowPosition) /
                          (static_cast<Real>(tuning.highPosition) - tuning.lowPosition);
        const Real shaped = span * (static_cast<Real>(tuning.highShape) - tuning.lowShape) + tuning.lowShape;
        Real value = amount * shaped * scale;
        if (value > tuning.cap)
            value = tuning.cap;
        return base + value;
    });
}
} // namespace racer_detail
} // namespace nfs::car
#endif
