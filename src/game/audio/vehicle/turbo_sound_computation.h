#pragma once
#include "game/audio/curves/interpolation_line.h"
#include "game/audio/legacy/cpathline.h"
#include "game/math/calculation.h"
namespace nfs::audio {
struct TurboVoice { void* inner; int parameters[6]; };
struct TurboTelemetry { math::Calculation engineBoost; float clock, rate, boost; unsigned stamp, owner; int blowoffState; };
struct TurboSettings { float capacity; int reward; unsigned softLevel, strongLevel; float drain; };
enum class TurboVoiceKind { Blowoff, Loop };
class TurboSoundServices {
public:
    virtual TurboTelemetry& Telemetry() = 0;
    virtual TurboSettings& Settings() = 0;
    virtual bool Paused() = 0;
    virtual int SoundGate() = 0;
    virtual const unsigned* PackedParameters() = 0;
    virtual bool VolumeGate() = 0;
    virtual TurboVoice* CreateVoice(TurboVoiceKind, const int (&parameters)[6]) = 0;
    virtual void ReleaseVoice(TurboVoice*) = 0;
    virtual unsigned ReadClaims(TurboVoice&) = 0;
    virtual void Publish(TurboVoice&) = 0;
    virtual ~TurboSoundServices() = default;
};
struct TurboSoundRuntime {
    unsigned char enabled;
    unsigned short voiceToken;
    TurboVoice* loopVoice;
    TurboVoice* blowoffVoice;
    InterpolationLine fade;
    int reward, blowoffLevel;
    unsigned variant, sourceStamp;
    float meter, fraction;
    unsigned char flourishing;
    cPathLine stages;
    unsigned state;
    float boost;
    float boostThreshold = 20;
    TurboSoundServices* services;
    unsigned* randomSeed;
    unsigned* blowoffCount;
    unsigned* loopCount;
};
unsigned TurboSoundDone(TurboSoundRuntime&);
void DriveTurboSound(TurboSoundRuntime&, unsigned stepBits);
int PlayTurboBlowoff(TurboSoundRuntime&, volatile unsigned& ownerCell);
int StartTurboLoop(TurboSoundRuntime&, const unsigned (&parameters)[5]);
int UpdateTurboSpool(TurboSoundRuntime&, const volatile float& stepCell);
void UpdateTurboSound(TurboSoundRuntime&, const volatile float& stepCell);
void PublishTurboSoundLevels(TurboSoundRuntime&);
void ReleaseTurboSoundVoices(TurboSoundRuntime&);
}
