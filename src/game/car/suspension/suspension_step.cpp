#include "game/car/suspension/suspension_step.h"
#include "game/car/suspension/chassis.h"
#include "game/car/suspension/chassis_balance.h"
#include "game/car/suspension/chassis_rest.h"
#include "game/car/suspension/chassis_aerodynamics.h"
#include "game/car/suspension/chassis_jump_stabilizer.h"
#include "game/car/suspension/suspension_drive_torque.h"
#include "game/car/suspension/simple_drive_torque.h"
#include "game/car/suspension/suspension_progressive_wheel_forces.h"
#include "game/car/suspension/suspensionspline.h"
#include "game/math/vectors/vector_constants.h"
#include "game/math/scalar/interval.h"
#include "game/car/physics/rigidbody_dynamics.h"
#include <bit>

namespace nfs::car {
namespace {
unsigned Bits(float value) { return std::bit_cast<unsigned>(value); }
void ZeroForce(SuspensionStepWheel& wheel) {
    wheel.force.bits[0] = math::vectorConstants.ReadZeroVectorBits(0);
    wheel.force.bits[1] = math::vectorConstants.ReadZeroVectorBits(1);
    wheel.force.bits[2] = math::vectorConstants.ReadZeroVectorBits(2);
}
void Place(Chassis& chassis, float height) {
    CenterOfGravityArguments input{};
    input.shift = 0.0f;
    input.heightInches = height;
    chassis.PlaceCenterOfGravity(input);
}
void Gather(Chassis& chassis, ChassisStateScalar& step, ChassisState& state) {
    ChassisStateArguments input{};
    input.first.bits = step.bits;
    input.state = &state;
    chassis.GatherState(input);
}
int Rest(Chassis& chassis, ChassisState& state) {
    ChassisRestArgument input{};
    input.state = reinterpret_cast<ChassisRestState*>(&state);
    return chassis.StabilizeAtRest(input);
}
int Selected(Chassis& chassis) {
#if defined(__i386__)
    using Fn = int NFS_THISCALL(void*);
    void* const list = &chassis.field_4c;
    const auto table = *static_cast<unsigned char**>(list);
    return (*reinterpret_cast<Fn**>(table + 0x4c))(list);
#else
    void* const list = chassis.nativeWheelList;
    return (*static_cast<ChassisNativeWheelTable**>(list))->selected(list);
#endif
}
void Aero(Chassis& chassis, ChassisState& state, float aero, float drag, float front, float rear,
          const void* tuning) {
    AerodynamicArguments input{};
    input.state = reinterpret_cast<const AerodynamicState*>(&state);
    // 68D8E0 names the first word dragShare even though the step calls it aero.
    input.dragShare = aero;
    input.aeroShare = drag;
    input.frontAnchorZ = front;
    input.rearAnchorZ = rear;
    input.tuning = static_cast<const AerodynamicTuning*>(tuning);
    chassis.ApplyAerodynamics(input);
}
} // namespace
void SpendWheelCounter(SuspensionStepWheel& wheel, float amount) {
    if (!(wheel.counter.value > 0.0f) || !(amount < wheel.counter.value)) {
        wheel.counter.bits = 0;
        return;
    }
    math::WithPrecision([&]<class Real>() { wheel.counter.value = Real(wheel.counter.value) - amount; });
}
void BeginSimpleWheelFrame(SuspensionStepWheel& wheel, unsigned slip, unsigned lateral, unsigned traction) {
    wheel.simpleSlip.bits = slip;
    wheel.wordE0 = 0;
    ZeroForce(wheel);
    wheel.traction.bits = traction;
    wheel.wordD8 = 0;
    wheel.wordDC = 0;
    wheel.simpleLateral.bits = lateral;
    reinterpret_cast<volatile unsigned char*>(&wheel.word10C)[1] = 0;
}
void BeginRacerWheelFrame(SuspensionStepWheel& wheel, unsigned slip, unsigned lateral, unsigned traction,
                          unsigned brake) {
    wheel.racerSlip.bits = slip;
    wheel.wordE0 = 0;
    wheel.traction.bits = 0;
    wheel.force.bits[0] = math::vectorConstants.ReadZeroVectorBits(0);
    wheel.force.bits[1] = math::vectorConstants.ReadZeroVectorBits(1);
    const unsigned z = math::vectorConstants.ReadZeroVectorBits(2);
    wheel.wordD8 = 0;
    wheel.wordDC = 0;
    wheel.force.bits[2] = z;
    wheel.simpleLateral.bits = 0x3f800000;
    wheel.racerTraction.bits = 0x3f800000;
    wheel.wordEC = traction;
    wheel.racerLateral.bits = lateral;
    wheel.word12C.bits = 0x3f800000;
    wheel.racerBrake.bits = brake;
}
void RacerSuspensionStepContext::SimulateStep(ChassisStateScalar& step) {
    if (required == nullptr || body == nullptr)
        return;
    const float* const tuning = owner->Tuning();
    const float height = tuning ? *static_cast<const volatile float*>(tuning + 3) : 0.0f;
    math::WithPrecision([&]<class Real>() {
        const float center = Real(heightInput) * Real(0.0f) + Real(height);
        Place(*chassis, center);
    });
    ChassisState state;
    Gather(*chassis, step, state);
    math::WithPrecision([&]<class Real>() {
        const Real left = Real(countdown) - state.step.value;
        RacerStepOwner* const savedOwner = owner;
        countdown = left > 0.0f ? left : Real(0.0f);
        airTime.bits = 0;
        if (savedOwner->Airborne())
            airTime.bits = 0x3f800000;
        else if (airTime.value > 0.0f) {
            const Real scaled = Real(state.step.value) * Real(0x1.555556p-2f);
            const Real remaining = Real(airTime.value) - scaled;
            airTime.value = remaining;
            airTime.value = remaining > 0.0f ? remaining : Real(0.0f);
        }
        if (airTime.value > 0.0f) {
            Real push = state.bodyAmount.value;
            RigidBodyDynamics* const sink = body;
            push = push * Real(airTime.value);
            push = push * Real(-19.62f);
            const float* const row = reinterpret_cast<const float*>(state.matrix + 0x10);
            const float force[3] = {float(push * Real(row[0])), float(push * Real(row[1])),
                                    float(push * Real(row[2]))};
            sink->AddLinearForce(force);
        }
    });
    const float slip = math::WithPrecision([&]<class Real>() {
        const Real wide = Real(math::InverseLerp_401ae0(state.speed.value, 10.0f, 71.0f)) + Real(0.5f);
        const unsigned short code = state.optionalCode;
        const float rounded = wide;
        return code ? rounded : 71.0f;
    });
    const float lateral = ComputeLateralGripScale_68d5f0(&state);
    float traction = sweep47::Chassis_ComputeTractionScale(&state);
    const float brake = math::WithPrecision([&]<class Real>() {
        const Real air = airTime.value;
        const unsigned char control = static_cast<unsigned char>(state.controlFlags);
        const float result = air * Real(0.85f) + Real(0.15f);
        if (!(control & 1u)) {
            const Real lift = owner->Lift();
            if (lift > 0.0f)
                traction = lift * Real(0.25f) + Real(traction);
        }
        return result;
    });
    for (unsigned i = 0; i < 4; ++i)
        BeginRacerWheelFrame(*wheels[i], Bits(slip), Bits(lateral), Bits(traction), Bits(brake));
    const unsigned short code = state.chassisCode;
    const float aero = math::WithPrecision(
        [&]<class Real>() { return float(Real(1.0f) - Real(airTime.value) * Real(0.75f)); });
    const unsigned rear = wheels[2]->anchorZ.bits, front = wheels[0]->anchorZ.bits;
    Aero(*chassis, state, aero, code == 1 ? 1.5f : 1.0f, std::bit_cast<float>(front),
         std::bit_cast<float>(rear), tuning);
    DriveTorqueArguments torque{};
    torque.state = &state;
    drive->Distribute(torque);
    forces->SolveWheelForces(state);
    for (unsigned i = 0; i < 4; ++i) {
        const unsigned fresh = step.bits;
        SpendWheelCounter(*wheels[i], std::bit_cast<float>(fresh));
    }
    resetFirst = 0;
    resetSecond = 0;
    chassis->UpdateTireHeat(state);
    jump->Update(state);
    Rest(*chassis, state);
}
void SimpleSuspensionStepContext::SimulateStep(ChassisStateScalar& step) {
    if (required == nullptr || body == nullptr || frame == nullptr || !owner->Enabled())
        return;
    const unsigned count = wheelCount;
    Place(*chassis, count >= 2 ? 2.0f : count == 0 ? -10.0f : 0.0f);
    ChassisState state;
    Gather(*chassis, step, state);
    if (restTimer.value > 3.0f && Rest(*chassis, state) == 1)
        return;
    const float slip = ComputeMaxSlip_68d420(&state);
    const float lateral = ComputeLateralGripScale_68d5f0(&state);
    const float traction = sweep47::Chassis_ComputeTractionScale(&state);
    for (unsigned i = 0; i < 4; ++i)
        BeginSimpleWheelFrame(*wheels[i], Bits(slip), Bits(lateral), Bits(traction));
    math::WithPrecision([&]<class Real>() {
        SimpleStepOwner* const held = owner;
        const float lift = Real(held->Size()[1]) * Real(0.25f);
        Real offset = Real(held->Height()) - Real(lift) * Real(0x1.45f306p-3f);
        if (offset < 0.0f)
            offset = -offset;
        const float rounded = offset;
        const float pitch = math::InverseLerp_401ae0(rounded, 0.0f, 0.0972222238779068f);
        Real load = Real(math::InverseLerp_401ae0(state.speed.value, 0.0f, 20.0f)) * Real(pitch);
        const unsigned short mode = state.chassisMode;
        load = load * Real(0.15f);
        if (mode == 6)
            load = 0.0f;
        const Real rear = load + Real(1.0f);
        wheels[2]->traction.value = rear;
        wheels[3]->traction.value = rear;
        float aero = 1.0f, drag = 1.0f;
        if (tuning != nullptr) {
            const Real grade = owner->Grade();
            aero = Real(-1.0f) * grade + Real(1.0f);
            drag = grade * Real(0.5f) + Real(1.0f);
        }
        if (state.chassisCode == 1 && !(drag > 1.5f))
            drag = 1.5f;
        const unsigned back = wheels[2]->anchorZ.bits, front = wheels[0]->anchorZ.bits;
        Aero(*chassis, state, aero, drag, std::bit_cast<float>(front), std::bit_cast<float>(back), nullptr);
    });
    drive->Distribute(state);
    forces->SolveWheelForces(state);
    for (unsigned i = 0; i < 4; ++i) {
        const unsigned fresh = step.bits;
        SpendWheelCounter(*wheels[i], std::bit_cast<float>(fresh));
    }
    resetWord = 0;
    if (Selected(*chassis) != 0)
        airborneTimer.bits = 0;
    else
        math::WithPrecision(
            [&]<class Real>() { airborneTimer.value = Real(step.value) + airborneTimer.value; });
    if (!(state.controlFlags & 2u))
        jump->Update(state);
    if (Rest(*chassis, state) != 1) {
        restTimer.bits = 0;
        return;
    }
    auto* const first = wheels[0];
    math::WithPrecision([&]<class Real>() {
        const Real heldStep = step.value;
        for (unsigned i = 0; i < 4; ++i) {
            auto* wheel = i == 0 ? first : wheels[i];
            wheel->wordD0 = 0;
            wheel->wordE8 = 0;
            wheel->wordF4 = 0;
            wheel->word100 = 0;
        }
        restTimer.value = heldStep + Real(restTimer.value);
    });
}
void SplineSuspensionStepContext::SimulateStep(ChassisStateScalar& step) {
    if (controls == nullptr || requiredSecond == nullptr || requiredFirst == nullptr)
        return;
    ChassisState state;
    Place(*chassis, 0.0f);
    Gather(*chassis, step, state);
    for (unsigned i = 0; i < 4; ++i) {
        auto* const initial = wheels[i];
        initial->force.bits[0] = math::vectorConstants.ReadZeroVectorBits(0);
        initial->force.bits[1] = math::vectorConstants.ReadZeroVectorBits(1);
        const unsigned zeroZ = math::vectorConstants.ReadZeroVectorBits(2);
        initial->traction.bits = 0;
        initial->force.bits[2] = zeroZ;
        if (!(i & 1u)) {
            const unsigned char mode = i < 2 ? frontMode : rearMode;
            wheels[i]->mode = mode;
        } else {
            auto* const wheel = wheels[i];
            wheel->mode = i < 2 ? frontMode : rearMode;
        }
        if (*settingsLimit != (i < 2 ? 0.0f : 1.0f)) {
            auto* const wheel = wheels[i];
            wheel->scale.bits = sourceScale.bits;
        }
    }
    controls->Brake(sourceScale.value != 0.0f ? 1.0f : 0.5f);
    const unsigned char front = frontMode, rear = rearMode;
    if (front == 0 && rear != 0) {
        controls->Second(1.0f);
        controls->First(0.0f);
    } else {
        controls->First(front != 0 && rear != 0 ? 1.0f : 0.0f);
        controls->Second(0.0f);
    }
    forces->SolveWheelForces(state);
    for (unsigned i = 0; i < 4; ++i) {
        const unsigned fresh = step.bits;
        SpendWheelCounter(*wheels[i], std::bit_cast<float>(fresh));
    }
    if (Selected(*chassis) != 0)
        settledTimer.bits = 0;
    else
        math::WithPrecision(
            [&]<class Real>() { settledTimer.value = Real(step.value) + Real(settledTimer.value); });
    if (*aeroShare > 0.0f) {
        const unsigned back = wheels[2]->anchorZ.bits, frontZ = wheels[0]->anchorZ.bits;
        const float share = *aeroShare;
        Aero(*chassis, state, 0.0f, share, std::bit_cast<float>(frontZ), std::bit_cast<float>(back), nullptr);
    }
}
} // namespace nfs::car
