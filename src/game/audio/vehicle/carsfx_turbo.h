#pragma once
#if defined(__x86_64__)
#include "game/audio/vehicle/turbo_sound_computation.h"
namespace nfs::audio {
struct TurboSound : TurboSoundRuntime { void Update(const volatile float&); int UpdateSpool(const volatile float&); void PublishLevels(); unsigned IsDone(); void Drive(unsigned); int PlayBlowoff(volatile unsigned&); int StartLoop(const unsigned (&)[5]); void ReleaseVoices(); };
using CARSFX_Turbo = TurboSound;
}
#else
#pragma once
#include <cstddef>
#include "game/math/sampling/average.h"

namespace nfs::audio {
// CARSFX_Turbo, allocation 4F7AA9 and table 899388. Unknown bytes stay opaque.
struct TurboSound {
    unsigned table;
    unsigned unk_04;
    unsigned char enabled;
    unsigned char unk_09[3];
    void* levels;
    void* packedParameters;
    void* car;
    void* source;
    unsigned short voiceToken;
    unsigned char unk_1e[6];
    unsigned kind;
    unsigned char unk_28;
    unsigned char unk_29[3];
    void* blowoffRecord;
    void* engine;
    void* loopVoice;
    void* blowoffVoice;
    unsigned char fade[0x14];
    float fadeValue;
    unsigned unk_54;
    void* attributes;
    int reward;
    int blowoffLevel;
    unsigned variant;
    unsigned sourceStamp;
    float meter;
    float fraction;
    unsigned unk_74;
    unsigned char flourishing;
    unsigned char unk_79[3];
    unsigned char stages[0x74];
    float shape;
    unsigned unk_f4;
    unsigned state;
    float boost;
    math::Average average;
    unsigned unk_128;
    float unk_12c;
    unsigned unk_130;
    void* extraRecord;

    TurboSound* Construct();
    void Destroy();
    static TurboSound* Create(volatile unsigned& allocationCell);
    TurboSound* Delete(const volatile unsigned& flagsCell);
    static unsigned TypeInfo();
    static unsigned TypeName();
    static unsigned ControllerKind(unsigned);
    void BindRecord(void*);
    void AttachSource(void*);
    void Detach();
    void Request();
    void Initialize();
    void ReleaseVoices();
    void Drive(unsigned stepBits);
    unsigned IsDone();
    int PlayBlowoff(volatile unsigned& ownerCell);
    int StartLoop(volatile unsigned* argumentCells);
    void Update(const volatile float& stepCell);
    int UpdateSpool(const volatile float& stepCell);
    void PublishLevels();
};
using CARSFX_Turbo = TurboSound;
static_assert(sizeof(TurboSound) == 0x138);
static_assert(offsetof(TurboSound, source) == 0x18);
static_assert(offsetof(TurboSound, voiceToken) == 0x1c);
static_assert(offsetof(TurboSound, blowoffVoice) == 0x38);
static_assert(offsetof(TurboSound, fade) == 0x3c);
static_assert(offsetof(TurboSound, fadeValue) == 0x50);
static_assert(offsetof(TurboSound, attributes) == 0x58);
static_assert(offsetof(TurboSound, meter) == 0x6c);
static_assert(offsetof(TurboSound, stages) == 0x7c);
static_assert(offsetof(TurboSound, shape) == 0xf0);
static_assert(offsetof(TurboSound, state) == 0xf8);
static_assert(offsetof(TurboSound, average) == 0x100);
static_assert(offsetof(TurboSound, extraRecord) == 0x134);
}  // namespace nfs::audio

#endif
