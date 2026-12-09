#pragma once
#include "game/audio/curves/interpolation_line.h"
#include "game/audio/vehicle/pitch_curve.h"
namespace nfs::audio {
struct NitrousVoice { void* inner; int parameters[9]; };
struct NitrousVehicle { int active; unsigned kind; unsigned char engineRequested; };
enum class NitrousVoiceKind { Effect, Engine };
class NitrousSoundServices {
public:
    virtual NitrousVehicle& EligibleVehicle() = 0;
    virtual NitrousVehicle& Vehicle() = 0;
    virtual const unsigned* PackedParameters() = 0;
    virtual bool CinematicActive() = 0;
    virtual bool VolumeGate() = 0;
    virtual int SoundGate() = 0;
    virtual NitrousVoice* CreateVoice(NitrousVoiceKind, const int* parameters, unsigned count) = 0;
    virtual void ReleaseVoice(NitrousVoice*) = 0;
    virtual int ReadClaims(NitrousVoice&) = 0;
    virtual void Publish(NitrousVoice&, unsigned count) = 0;
    virtual ~NitrousSoundServices() = default;
};
struct NitrousSoundRuntime {
    unsigned char enabled;
    unsigned char outputMode;
    int state;
    NitrousVoice* effectVoice;
    NitrousVoice* engineVoice;
    InterpolationLine fade;
    unsigned* levels;
    NitrousSoundServices* services;
    PitchCurveTables pitchTables;
};
int PlayNitrousEffect(NitrousSoundRuntime&, volatile unsigned& modeCell);
void StopNitrousEffect(NitrousSoundRuntime&);
void CreateNitrousEngineVoice(NitrousSoundRuntime&);
void UpdateNitrousState(NitrousSoundRuntime&);
void UpdateNitrousVoiceParameters(NitrousSoundRuntime&);
void ReleaseNitrousVoices(NitrousSoundRuntime&);
}
