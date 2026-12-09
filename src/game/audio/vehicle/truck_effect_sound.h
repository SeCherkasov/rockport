#if defined(__x86_64__)
#pragma once
#include "game/audio/vehicle/truck_sound_computation.h"
namespace nfs::audio { struct TruckEffectSound : TruckEffectRuntime { void Update(); void Publish(); void Stop(); }; }
#else
#pragma once

#include <cstddef>

namespace nfs::audio {

// Csis block allocated at 4F123C/4F13F3. The first word is owned by Build.
struct __attribute__((may_alias)) TruckEffectRecord {
    void* inner;
    int seed;
    int volume;
    int offset;
    int pitch;
    int rate;
    unsigned word18;
    int limit;
    unsigned word20;
};

// SFXObj_TruckFX, table 899A8C; factory 4F8E00 allocates 34h bytes.
struct __attribute__((may_alias)) TruckEffectSound {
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
    TruckEffectRecord* record;
    float previousSpan;
    unsigned char brakeLatch;
    unsigned char unk_31[3];

    TruckEffectSound* Construct();
    static TruckEffectSound* Create(unsigned allocationEnd);
    void Destroy();
    TruckEffectSound* Delete(const volatile unsigned& flagsCell);
    void* Start();
    void Stop();
    void Update();
    void Publish();
    static unsigned TypeInfo();
    static unsigned TypeName();
    static int PlayerKind();
    static void BindNoop();

private:
    static int Clamp(int value, int low, int high);
    static int GatedLowHalf(void* levels);
    static void ReleaseRecord(TruckEffectRecord* record);
    TruckEffectRecord* BuildRecord(unsigned seed, int stage);
    bool SelectRecord();
    static long double ForwardSpan(void* state);
    static long double SidewaysSpan(void* state);
};

static_assert(sizeof(TruckEffectRecord) == 0x24);
static_assert(offsetof(TruckEffectRecord, seed) == 4);
static_assert(offsetof(TruckEffectRecord, pitch) == 0x10);
static_assert(offsetof(TruckEffectRecord, word20) == 0x20);
static_assert(sizeof(TruckEffectSound) == 0x34);
#define TRUCK_EFFECT_OFFSET(member, offset) \
    static_assert(offsetof(TruckEffectSound, member) == offset)
TRUCK_EFFECT_OFFSET(table, 0);
TRUCK_EFFECT_OFFSET(unk_04, 4);
TRUCK_EFFECT_OFFSET(enabled, 8);
TRUCK_EFFECT_OFFSET(packedParameters, 0xc);
TRUCK_EFFECT_OFFSET(levels, 0x10);
TRUCK_EFFECT_OFFSET(source, 0x14);
TRUCK_EFFECT_OFFSET(compatibleSource, 0x18);
TRUCK_EFFECT_OFFSET(voiceToken, 0x1c);
TRUCK_EFFECT_OFFSET(kind, 0x24);
TRUCK_EFFECT_OFFSET(record, 0x28);
TRUCK_EFFECT_OFFSET(previousSpan, 0x2c);
TRUCK_EFFECT_OFFSET(brakeLatch, 0x30);
#undef TRUCK_EFFECT_OFFSET
}  // namespace nfs::audio

#endif
