#pragma once
#include "game/audio/vehicle/vehicle_effect_services.h"
namespace nfs::audio {
struct SparkChatterTelemetry { int carKind, mode, recordState, initialVolume; unsigned char requested, flag; float clock, speed; };
struct SparkChatterLevels { const void* selected; unsigned limit; };
struct SparkChatterRuntime {
    unsigned char enabled;
    VehicleEffectVoice* node;
    SparkChatterTelemetry* telemetry;
    const unsigned* packedParameters;
    SparkChatterLevels* levels;
    const void* selected;
    unsigned* dirty;
    unsigned* initialized;
    unsigned* initialClaims;
    VehicleEffectServices* services;
};
void AcquireSparkChatterVoice(SparkChatterRuntime&);
void UpdateSparkChatterSound(SparkChatterRuntime&);
void PublishSparkChatterSound(SparkChatterRuntime&);
void PublishSparkChatterLimit(SparkChatterRuntime&);
}
