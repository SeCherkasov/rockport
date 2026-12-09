#pragma once
#include "game/audio/vehicle/stitch_effect_services.h"
#include "game/audio/curves/range_curve.h"
namespace nfs::audio {
struct BottomOutTelemetry {
    bool grounded[4], special;
    float orientation[3], frontCompression[2], rearCompression[2];
    unsigned char requested;
    unsigned requestedLevel;
};
struct BottomOutRuntime {
    StitchEffectVoice* single;
    StitchEffectVoice* transient[3];
    float strengths[3];
    StitchEffectVoice* auxiliary;
    unsigned char flags[4];
    float timers[4];
    unsigned char latch;
    BottomOutTelemetry* telemetry;
    unsigned* levels;
    const unsigned* packedParameters;
    int* counters;
    RangeCurve* curve;
    StitchEffectServices* services;
};
void LandBottomOutSound(BottomOutRuntime&, const volatile float& strength, unsigned char marker);
void StartBottomOutSound(BottomOutRuntime&, unsigned level);
void UpdateBottomOutSound(BottomOutRuntime&, const volatile unsigned& elapsed);
void PublishBottomOutSound(BottomOutRuntime&);
}
