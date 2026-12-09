#pragma once
#include "game/audio/vehicle/vehicle_effect_services.h"
#include "game/audio/vehicle/pitch_curve.h"
namespace nfs::audio {
struct TruckSoundTelemetry { float velocity[3], throttle, brake; unsigned alternate; };
struct TruckEffectRuntime {
    VehicleEffectVoice* record;
    TruckSoundTelemetry* telemetry;
    const unsigned* levels;
    float previousSpan;
    unsigned char brakeLatch;
    VehicleEffectServices* services;
    PitchCurveTables pitchTables;
    unsigned* randomSeed;
};
VehicleEffectVoice* BuildTruckSoundRecord(TruckEffectRuntime&, unsigned seed);
void UpdateTruckEffectSound(TruckEffectRuntime&);
void PublishTruckEffectSound(TruckEffectRuntime&);
void StopTruckEffectSound(TruckEffectRuntime&);
}
