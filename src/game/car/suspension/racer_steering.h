#pragma once

#include "game/car/suspension/chassis_state.h"
#include "game/car/suspension/racer_wheel_control.h"
#include "game/car/suspension/ackerman.h"
#include "game/car/suspension/racer_drift.h"
#include "game/car/suspension/suspension_burnout_pulse.h"
#include "game/math/sampling/average_window.h"
#include "game/math/sampling/sample_table.h"
#include <span>

namespace nfs::car {
struct RacerSteeringArguments;
union RacerSteeringInput;
struct RacerHumanSteeringFrame;
struct RacerSteeringRangeArguments;
struct RacerSteeringRangeFrame;
struct BurnoutTuning;
enum class RacerSteeringGraph { Range, AlternateRange, Speed, Demand, HumanDemand, Rate, HumanRate };

struct RacerSteeringAttributes {
    std::span<const float> yawLimits;
    union {
        volatile float range;
        volatile unsigned scaleBits;
    };
};
struct RacerShapedOffsetTuning {
    const volatile float& lowPosition;
    const volatile float& lowShape;
    const volatile float& highPosition;
    const volatile float& cap;
    const volatile float& highShape;
    const volatile float& gate;
    const volatile float& magnitudeDegrees;
};
struct RacerSteeringGlobals {
    const volatile float& rangeBoost;
    const volatile float& minimumTraction;
    const volatile float& tractionRecovery;
    const volatile float& tractionDecay;
    const volatile float& handbrakeYaw;
    const volatile float& handbrakeSpeed;
};
struct RacerSteeringInputTable {
    unsigned char (*enabled)(void*);
};
struct RacerSteeringOwnerTable {
    void* (*player)(void*);
};
struct RacerSteeringPlayerTable {
    void* (*driver)(void*);
    void* (*settings)(void*);
};
struct RacerSteeringDriverTable {
    unsigned char (*enabled)(void*);
    int (*kind)(void*);
};
struct RacerSteeringVehicleTable {
    RacerWheelTuning* (*tunings)(void*);
};
struct RacerSteeringSpanTable {
    math::Calculation (*span)(void*);
};
struct RacerSteeringSpinTable {
    void (*publish)(void*, const void*);
};
struct RigidBody;
// Borrowed publication adapter for the actual 696FF0 angular-velocity sink.
struct RacerSteeringBody {
    const RacerSteeringSpinTable* table;
    RigidBody* body;
    explicit RacerSteeringBody(RigidBody&);
    void* Interface() { return this; }
};
static_assert(offsetof(RacerSteeringBody, table) == 0);

// The native owner retains mutable controls and borrowed attribute/tyre views.
// Graph samples and defaults are supplied by their external data owner.
struct RacerSteeringContext {
    RacerSteeringContext() = default;
    RacerSteeringContext(const RacerSteeringContext&) = delete;
    RacerSteeringContext& operator=(const RacerSteeringContext&) = delete;
    RacerSteeringContext(RacerSteeringContext&&) = delete;
    RacerSteeringContext& operator=(RacerSteeringContext&&) = delete;
    void* volatile owner = nullptr;
    void* volatile wheelTuningSource = nullptr;
    void* volatile transmissionRecord = nullptr;
    void* volatile unkInterface_e8 = nullptr;
    void* volatile unkInterface_f0 = nullptr;
    void* volatile unkInterface_f4 = nullptr;
    void* volatile steeringAttributes = nullptr;
    void* volatile wheels[4]{};
    ChassisStateScalar driftCharge{}, driftFraction{}, yawTractionControl{};
    ChassisStateScalar wallSteerLeft{}, wallSteerRight{}, steeringRange{};
    volatile unsigned wallSteerGate = 0, steeringSecondWord = 0, steeringFirstResult = 0;
    volatile unsigned angleBits = 0;
    union {
        volatile float previousSample = 0;
        volatile unsigned previousSampleBits;
    };
    volatile float rememberedRange = 0, collisionTimer = 0;
    math::AverageWindow demandWindow{}, rateWindow{};
    const math::SampleTable* graphs[7]{};
    const math::ParameterGraph* collisionGraph = nullptr;
    const volatile float* defaultYawLimit = nullptr;
    const RacerSteeringGlobals* globals = nullptr;
    const AckermanAxle* axle = nullptr;
    const RacerShapedOffsetTuning* shaping = nullptr;
    const RacerDriftView* drift = nullptr;
    SuspensionBurnoutPulse burnout{};
    const BurnoutTuning* burnoutTuning = nullptr;

    // Named views of the original shared cells used by the human controller.
    void* volatile& controls = owner;
    RacerSteeringAttributes* volatile& attributes =
        reinterpret_cast<RacerSteeringAttributes* volatile&>(steeringAttributes);
    volatile float& blend = driftCharge.value;
    volatile float& smoothedDemand = demandWindow.samples.mean;
    volatile float& smoothedRate = rateWindow.samples.mean;

    void Steer(RacerSteeringArguments&);
    void WallSteer(ChassisState&);
    math::Calculation YawControlLimit(ChassisStateScalar&);
    math::Calculation LeadingYawLimit();
    void PublishWallRotation(ChassisState&, math::Calculation);
    math::Calculation CalculateSteeringSpeed(RacerSteeringInput&);
    math::Calculation DoHumanSteering(RacerSteeringInput&);
    int DriverSteeringKind();
    void PrepareHumanSteering(RacerHumanSteeringFrame&, RacerSteeringInput&);
    void LimitHumanSteering(RacerHumanSteeringFrame&, RacerSteeringInput&);
    void AdvanceHumanSteering(RacerHumanSteeringFrame&, RacerSteeringInput&);
    void PublishHumanSteering(RacerHumanSteeringFrame&, RacerSteeringInput&);
    math::Calculation CalculateMaximumSteering(RacerSteeringRangeArguments&);
    bool PrepareSteeringRange(RacerSteeringRangeFrame&, RacerSteeringRangeArguments&);
    void BoostSteeringRange(RacerSteeringRangeFrame&, RacerSteeringRangeArguments&);
    void TuneSteeringRange(RacerSteeringRangeFrame&, RacerSteeringRangeArguments&);
    math::Calculation PublishSteeringRange(RacerSteeringRangeFrame&, RacerSteeringRangeArguments&);
    void TuneWheelParameters(const ChassisState&);
    void TuneBorrowedWheelParameters(RacerWheelControlInput&);
    void PrepareWheelControls(RacerWheelControlFrame&);
    void ApplyWheelControls(RacerWheelControlFrame&, unsigned);
    void CompleteWheelControls(RacerWheelControlFrame&);
    void UpdateDrift(const ChassisState&);

    static math::Calculation CalculateSteeringSpeedEntry(void*, const void*);
    static math::Calculation HumanSteeringEntry(void*, void*);
    static math::Calculation MaximumSteeringEntry(void*, const void*, int);
};

// The original SteerEntry stack order is state, second, first.
void PrepareRacerWheelSteering(RacerSteeringContext&, ChassisState&, float* first, float* second);
void TuneRacerWheelParameters(RacerSteeringContext&, const ChassisState&);
} // namespace nfs::car
