#pragma once
#include "game/math/curves/parameter_graph.h"
#include "game/math/sampling/sample_table.h"

namespace nfs::car {
struct ChassisState;
struct RacerDriftView {
    volatile int& mode;
    volatile float& fraction;
    const volatile float& charge;
    const volatile float& averagedSteering;
    const volatile unsigned& groundedWheels;
    void* const volatile* wheels;
    const math::ParameterGraph& damping;
    // The graph may leave this borrowed raw scratch cell untouched.
    float& dampingScratch;
    const math::SampleTable& friction;
    void* owner;
    void* (*player)(void* owner);
    void (*chargeGameBreaker)(void* player, float charge);
    void (*applyTorque)(void* owner, const float* moment);
};
void UpdateRacerDrift(const RacerDriftView& drift, const ChassisState& state);
} // namespace nfs::car
