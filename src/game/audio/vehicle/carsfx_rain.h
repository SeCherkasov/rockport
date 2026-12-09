#pragma once
#if defined(__x86_64__)
#include "game/audio/vehicle/rain_sound_computation.h"
namespace nfs::audio {
struct RainSound : RainSoundRuntime {
void Play(); void Stop(); void ReleaseVoice(); void RearmVoice();
void Update(const volatile float&); void Announce(); void PublishLevels();
};
using CARSFX_Rain = RainSound;
}
#else

#include <cstddef>

namespace nfs::audio {

// CARSFX_Rain: allocation 4F8100, table 8996CC (14 slots).
struct RainSound {
    unsigned table;
    unsigned unk_04;
    unsigned char enabled;
    unsigned char pad_09[3];
    void* levels;
    void* packedParameters;
    void* car;
    void* source;
    unsigned short unk_1c;
    unsigned char pad_1e[6];
    unsigned kind;
    float intensity;
    unsigned previousIntensity;
    float thunderClock;
    float nextThunder;
    unsigned char announced;
    unsigned char pad_39[0x3];
    unsigned thunderCount;
    float fade;
    unsigned char stopping;
    unsigned char pad_45[0x3];
    void* voice;
    void* weatherBinding;

    RainSound* Initialize();
    static RainSound* Create(unsigned end);
    void Destroy();
    RainSound* Delete(const volatile unsigned& flagsCell);
    void ReleaseVoice();
    void Play();
    void Stop();
    void RearmVoice();
    void Update(const volatile float& stepCell);
    void Announce();
    void PublishLevels();
    void BindWeather(void* item);
    void* MarkPacked();
    static unsigned TypeInfo();
    static unsigned TypeName();
    static unsigned ControllerKind(unsigned request);
};

static_assert(sizeof(RainSound) == 0x50);
static_assert(offsetof(RainSound, enabled) == 8);
static_assert(offsetof(RainSound, levels) == 0xc);
static_assert(offsetof(RainSound, packedParameters) == 0x10);
static_assert(offsetof(RainSound, car) == 0x14);
static_assert(offsetof(RainSound, source) == 0x18);
static_assert(offsetof(RainSound, unk_1c) == 0x1c);
static_assert(offsetof(RainSound, kind) == 0x24);
static_assert(offsetof(RainSound, intensity) == 0x28);
static_assert(offsetof(RainSound, previousIntensity) == 0x2c);
static_assert(offsetof(RainSound, thunderClock) == 0x30);
static_assert(offsetof(RainSound, nextThunder) == 0x34);
static_assert(offsetof(RainSound, announced) == 0x38);
static_assert(offsetof(RainSound, thunderCount) == 0x3c);
static_assert(offsetof(RainSound, fade) == 0x40);
static_assert(offsetof(RainSound, stopping) == 0x44);
static_assert(offsetof(RainSound, voice) == 0x48);
static_assert(offsetof(RainSound, weatherBinding) == 0x4c);
using CARSFX_Rain = RainSound;

}  // namespace nfs::audio

#endif
