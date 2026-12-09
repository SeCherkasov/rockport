#if defined(__x86_64__)
#pragma once
#include "game/audio/vehicle/helicopter_sound_computation.h"
namespace nfs::audio { struct HelicopterEffectSound : HelicopterEffectRuntime { void CreateVoice(); void ProcessUpdate(); }; }
#else
#pragma once

#include <cstddef>

namespace nfs::audio {
using HelicopterEffectWord = unsigned;

// SFXObj_Helicopter, table 8999BC; factory 4F8BC0 allocates 60h bytes.
struct HelicopterEffectSound {
    unsigned table;
    unsigned unk_04;
    unsigned char enabled;
    unsigned char unk_09[3];
    void* packedParameters;
    void* levels;
    void* source;
    void* compatibleSource;
    unsigned short voiceToken;
    unsigned char unk_1E[6];
    unsigned kind;
    unsigned unk_28;
    unsigned unk_2C;
    unsigned unk_30;
    unsigned unk_34;
    unsigned unk_38;
    int speed;
    int distance;
    unsigned unk_44;
    unsigned unk_48;
    unsigned unk_4C;
    unsigned unk_50;
    int rotation;
    void* voice;
    void* helicopter;

    HelicopterEffectSound* Construct();
    void Destroy();
    static HelicopterEffectSound* Create(unsigned allocationEnd);
    HelicopterEffectSound* Delete(const volatile HelicopterEffectWord& flagsCell);
    static unsigned TypeInfo();
    static unsigned TypeName();
    static int PlayerKind(unsigned value);
    static void Tick();
    void BindHelicopter(void* player);
    void CreateVoice();
    void Stop();
    void ProcessUpdate();
};
static_assert(sizeof(HelicopterEffectSound) == 0x60);
#define HELICOPTER_EFFECT_OFFSET(member, offset) \
    static_assert(offsetof(HelicopterEffectSound, member) == offset)
HELICOPTER_EFFECT_OFFSET(table, 0);
HELICOPTER_EFFECT_OFFSET(enabled, 8);
HELICOPTER_EFFECT_OFFSET(packedParameters, 0xc);
HELICOPTER_EFFECT_OFFSET(levels, 0x10);
HELICOPTER_EFFECT_OFFSET(source, 0x14);
HELICOPTER_EFFECT_OFFSET(compatibleSource, 0x18);
HELICOPTER_EFFECT_OFFSET(voiceToken, 0x1c);
HELICOPTER_EFFECT_OFFSET(kind, 0x24);
HELICOPTER_EFFECT_OFFSET(unk_28, 0x28);
HELICOPTER_EFFECT_OFFSET(unk_2C, 0x2c);
HELICOPTER_EFFECT_OFFSET(unk_30, 0x30);
HELICOPTER_EFFECT_OFFSET(unk_34, 0x34);
HELICOPTER_EFFECT_OFFSET(unk_38, 0x38);
HELICOPTER_EFFECT_OFFSET(speed, 0x3c);
HELICOPTER_EFFECT_OFFSET(distance, 0x40);
HELICOPTER_EFFECT_OFFSET(unk_44, 0x44);
HELICOPTER_EFFECT_OFFSET(unk_48, 0x48);
HELICOPTER_EFFECT_OFFSET(unk_4C, 0x4c);
HELICOPTER_EFFECT_OFFSET(unk_50, 0x50);
HELICOPTER_EFFECT_OFFSET(rotation, 0x54);
HELICOPTER_EFFECT_OFFSET(voice, 0x58);
HELICOPTER_EFFECT_OFFSET(helicopter, 0x5c);
#undef HELICOPTER_EFFECT_OFFSET
}  // namespace nfs::audio

#endif
