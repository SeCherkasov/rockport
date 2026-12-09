#pragma once
namespace nfs::audio {
struct WheelSoundWheel {
    float force[2];
    float magnitude;
    unsigned grounded;
    float reading;
    unsigned char surfaceKind;
};
struct WheelSoundTelemetry {
    int carKind;
    float up[3];
    float ahead[3];
    float position[3];
    WheelSoundWheel wheels[4];
};
struct WheelSoundSettings {
    float aheadScale, upScale;
    float forceScale[2];
    float outputLow, outputHigh, inputLow, inputHigh;
};
struct WheelSoundTrace { float reading, level; unsigned char flag; };
struct WheelSoundSurface { void* record; unsigned key; };
class WheelSoundServices {
public:
    virtual WheelSoundSurface Terrain(unsigned wheel) = 0;
    virtual WheelSoundSurface BlockedSurface() = 0;
    virtual void AssignSurface(unsigned slot, const WheelSoundSurface&) = 0;
    virtual ~WheelSoundServices() = default;
};
struct WheelSoundRuntime {
    const WheelSoundTelemetry* telemetry;
    const WheelSoundSettings* settings;
    WheelSoundTrace* trace;
    WheelSoundServices* services;
    struct TireForce { float longitudinal, lateral; } forces[4];
    float middlePairTotals[2], endPairTotals[2];
    float magnitudes[4], levels[4];
    WheelSoundSurface surfaces[4];
    float leadPoint[3], trailPoint[3];
    unsigned char endPairActive, middlePairActive;
};
void UpdateWheelSoundPositions(WheelSoundRuntime&);
void UpdateWheelSoundSurfaces(WheelSoundRuntime&);
void UpdateWheelSoundParameters(WheelSoundRuntime&);
}
