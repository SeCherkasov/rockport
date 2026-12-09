#pragma once
#include "game/audio/state/sound_state_trigger.h"
namespace nfs::audio {
struct SoundStateTelemetry {
    unsigned short heading;
    float velocity[3];
    float previousVelocity[3];
    float slip;
};
struct SoundStateRuntime {
    SoundStateTrigger triggers[5];
    const SoundStateTelemetry* telemetry;
    const float* clock;
    unsigned currentState;
    unsigned previousState;
    unsigned char stateChanged;
    unsigned stateTimestampBits;
};
struct SoundStateMotion {
    const float* velocity;
    const float* previousVelocity;
};
class SoundStateUpdateSource {
public:
    virtual unsigned short Heading() = 0;
    virtual SoundStateMotion Motion() = 0;
    virtual unsigned SlipBits() = 0;
    virtual ~SoundStateUpdateSource() = default;
};
void UpdateSoundStateTriggers(SoundStateTrigger (&)[5], SoundStateUpdateSource&, unsigned elapsedBits);
void UpdateSoundStateTrigger(SoundStateTrigger&, unsigned sampleBits, unsigned elapsedBits);
void UpdateSoundState(SoundStateRuntime&, unsigned elapsedBits);
void ReadSoundStateReadiness(const SoundStateRuntime&, char* flags);
void SelectSoundState(SoundStateRuntime&);
void PushSoundState(SoundStateRuntime&, unsigned state);
}
