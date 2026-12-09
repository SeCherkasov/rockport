#pragma once
#include "game/audio/vehicle/stitch_effect_services.h"
#include "game/math/calculation.h"
namespace nfs::audio {
struct TrafficWooshTelemetry { bool enabled, eligible; float position[3], velocity[2], clock; };
class TrafficWooshServices : public StitchEffectServices {
public:
    virtual bool Nearby(const float* position, float radius) = 0;
    virtual const float* ClosestVelocity(const float* position) = 0;
    virtual unsigned EffectKind() = 0;
};
struct TrafficWooshRuntime {
    StitchEffectVoice* wrapper;
    float lastStart;
    TrafficWooshTelemetry* telemetry;
    unsigned* levels;
    const unsigned* packedParameters;
    int* counter;
    TrafficWooshServices* services;
};
math::Calculation TrafficWooshRelativeSpeed(TrafficWooshRuntime&);
void TryStartTrafficWoosh(TrafficWooshRuntime&);
void PlayTrafficWooshSelected(TrafficWooshRuntime&, void* stitch, int index);
void PublishTrafficWooshParameters(TrafficWooshRuntime&, StitchEffectVoice* held);
void UpdateTrafficWoosh(TrafficWooshRuntime&);
}
