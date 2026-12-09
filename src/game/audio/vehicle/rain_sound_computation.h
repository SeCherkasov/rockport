#pragma once
#include "game/math/calculation.h"
namespace nfs::audio {
struct RainVoice { void* inner; int parameters[10]; };
struct RainControl { int mode, active; };
class RainSoundServices {
public:
    virtual float Intensity() = 0;
    virtual bool StreamingActive() = 0;
    virtual bool CanAnnounce() = 0;
    virtual void Moment(unsigned event) = 0;
    virtual RainVoice* CreateVoice(const int (&parameters)[10]) = 0;
    virtual void ReleaseVoice(RainVoice*) = 0;
    virtual void ReadClaims(RainVoice&) = 0;
    virtual RainControl& Control() = 0;
    virtual const unsigned* PackedParameters() = 0;
    virtual void Publish(RainVoice&) = 0;
    virtual ~RainSoundServices() = default;
};
struct RainSoundRuntime {
    float intensity;
    unsigned previousIntensity;
    float thunderClock;
    float nextThunder;
    unsigned char announced;
    unsigned thunderCount;
    float fade;
    unsigned char stopping;
    RainVoice* voice;
    RainSoundServices* services;
    unsigned* randomSeed;
    int* levels;
};
void PlayRainSound(RainSoundRuntime&);
void StopRainSound(RainSoundRuntime&);
void ReleaseRainVoice(RainSoundRuntime&);
void AnnounceRainSound(RainSoundRuntime&);
void UpdateRainSound(RainSoundRuntime&, const volatile float& stepCell);
void RearmRainVoice(RainSoundRuntime&);
void PublishRainSoundLevels(RainSoundRuntime&);
}
