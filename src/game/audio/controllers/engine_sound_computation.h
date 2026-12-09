#pragma once
#include "game/audio/controllers/physics_sound_computation.h"
#include "game/audio/curves/interpolation_line.h"
#include "game/audio/legacy/cpathline.h"
namespace nfs::audio {
struct EngineSoundSettings {
    int mode;
    float torque;
    float rpm;
    float volume;
    float targetRpm;
    int filterDepth, filterPeriod;
    int torqueDepth, torquePeriod;
    int rpmDepth, rpmPeriod;
};
enum class AccelTransitionState : unsigned;
struct EngineSoundStateSource {
    int active;
    float rpm;
    float torque;
    // AccelTransition publishes through its live ramp fields. Other source kinds
    // retain the three scalar fields above.
    const AccelTransitionState* transitionState = nullptr;
    const float* transitionRpm = nullptr;
    const float* transitionTorque = nullptr;
    int Active() const { return transitionState ? static_cast<int>(*transitionState) : active; }
    const float& Rpm() const { return transitionRpm ? *transitionRpm : rpm; }
    const float& Torque() const { return transitionTorque ? *transitionTorque : torque; }
};
// Borrowed fields of the same vehicle record/output used by PhysicsSound.
struct EngineSoundVehicle {
    PhysicsSoundOutput* sound;
    float physicalTorque;
    unsigned forced;
    float normalizedTorque;
    float mixerFeedback;
    float position[3];
    float direction[3];
    int ownerKind;
    int momentKind;
    int previousSurface;
};
class EngineSoundServices {
public:
    virtual unsigned short ListenerToken() = 0;
    virtual void ListenerVector(const float*) = 0;
    virtual int FilterRate() = 0;
    virtual void Moment(unsigned event) = 0;
    virtual ~EngineSoundServices() = default;
};
struct EngineSoundRuntime {
    EngineSoundSettings* settings;
    EngineSoundStateSource* stateSource;
    EngineSoundVehicle* vehicle;
    math::Average torqueSamples;
    math::Average rpmSamples;
    float countdown;
    unsigned char rollingStart;
    int volume;
    unsigned char redlining;
    unsigned char risingRpm;
    float rpmSlew;
    float rpm;
    unsigned previousRpm;
    float smoothedRpm;
    float torque;
    float smoothedTorque;
    unsigned char quiet;
    float filterLfo;
    float rpmLfo;
    float torqueLfo;
    cPathLine compression;
    EngineSoundServices* services;
    int* measures;
    float position[3];
    RangeCurve* redlineCurve;
    InterpolationLine torqueEnvelope;
    InterpolationLine rpmEnvelope;
    unsigned char previousRedlining;
    unsigned char compressionPending;
    unsigned char reported;
    unsigned short rpmPhase, torquePhase, filterPhase;
    int filter;
    unsigned* randomSeed;
};
void UpdateEngineSoundRpm(EngineSoundRuntime&, const volatile unsigned& elapsedWord);
void UpdateEngineSoundTorque(EngineSoundRuntime&);
void UpdateEngineSoundVolume(EngineSoundRuntime&);
bool EngineSoundIsQuiet(const EngineSoundRuntime&);
void PublishEngineSoundPosition(EngineSoundRuntime&);
void PublishEngineSoundPoint(float destination[3], const float origin[3],
                             const float direction[3], int pointOfView);
void UpdateEngineSoundOscillators(EngineSoundRuntime&, const volatile unsigned&);
void UpdateEngineSoundCompression(EngineSoundRuntime&, const volatile unsigned&);
void UpdateEngineSoundFilter(EngineSoundRuntime&);
void UpdateEngineSoundRedline(EngineSoundRuntime&, const volatile unsigned&);
void UpdateEngineSound(EngineSoundRuntime&, const volatile unsigned& elapsedWord,
                       unsigned residualMomentEvent);
void ReportEngineSoundMoment(EngineSoundRuntime&, unsigned residualEvent);
}
