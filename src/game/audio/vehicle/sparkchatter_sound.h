#if defined(__x86_64__)
#pragma once
#include "game/audio/vehicle/sparkchatter_sound_computation.h"
namespace nfs::audio { struct SparkChatterSound : SparkChatterRuntime { void Acquire(); void Update(); void Publish(); void PublishLimit(); }; }
#else
#pragma once
#include <cstddef>

namespace nfs::audio {
// CARSFX_SparkChatter: table 8993BC, allocation 74 at 4F7B10.
struct SparkChatterSound {
    unsigned table;
    unsigned unk_04;
    unsigned char enabled;
    unsigned char unk_09[3];
    union { void* levels; void* field_c; };
    void* packedParameters;
    void* car;
    union { void* source; unsigned char* field_18; };
    unsigned short voiceToken;
    unsigned char unk_1e[6];
    unsigned kind;
    void* record;
    void* node;
    unsigned unk_30;
    void* attributes;
    SparkChatterSound* owner;
    unsigned char unk_3c[8];
    unsigned matchCallback;
    SparkChatterSound** matchOwner;
    unsigned char unk_4c[12];
    SparkChatterSound** storeOwner;
    unsigned char unk_5c[8];
    unsigned unlinkCallback;
    SparkChatterSound** unlinkOwner;
    union { const void* selected; const void* field_6c; };
    void* extraRecord;

    SparkChatterSound* Construct();
    void Destroy();
    static SparkChatterSound* Create(unsigned end);
    SparkChatterSound* Delete(const volatile unsigned& flagsCell);
    static unsigned TypeInfo();
    static unsigned TypeName();
    static unsigned ControllerKind(unsigned request);
    void BindRecord(void* item);
    void AttachSource(void* source);
    void Acquire();
    void Release();
    void ReleaseNode(void* held);
    void Request();
    void Update();
    void Publish();
    void PublishLimit();
    static void* Match(SparkChatterSound* volatile& ownerCell, void* event, void* record);
    static void* Unlink(SparkChatterSound* volatile& ownerCell, void* record);
    static unsigned Store(const volatile unsigned* source, SparkChatterSound* const volatile* target);
};
using CARSFX_SparkChatter = SparkChatterSound;
static_assert(sizeof(SparkChatterSound) == 0x74);
static_assert(offsetof(SparkChatterSound, levels) == 0xc);
static_assert(offsetof(SparkChatterSound, source) == 0x18);
static_assert(offsetof(SparkChatterSound, kind) == 0x24);
static_assert(offsetof(SparkChatterSound, record) == 0x28);
static_assert(offsetof(SparkChatterSound, node) == 0x2c);
static_assert(offsetof(SparkChatterSound, attributes) == 0x34);
static_assert(offsetof(SparkChatterSound, owner) == 0x38);
static_assert(offsetof(SparkChatterSound, matchCallback) == 0x44);
static_assert(offsetof(SparkChatterSound, matchOwner) == 0x48);
static_assert(offsetof(SparkChatterSound, storeOwner) == 0x58);
static_assert(offsetof(SparkChatterSound, unlinkCallback) == 0x64);
static_assert(offsetof(SparkChatterSound, unlinkOwner) == 0x68);
static_assert(offsetof(SparkChatterSound, selected) == 0x6c);
static_assert(offsetof(SparkChatterSound, extraRecord) == 0x70);
}  // namespace nfs::audio

#endif
