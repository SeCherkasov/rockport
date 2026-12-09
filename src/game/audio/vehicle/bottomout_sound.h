#if defined(__x86_64__)
#pragma once
#include "game/audio/vehicle/bottomout_sound_computation.h"
namespace nfs::audio { struct BottomOutSound : BottomOutRuntime { void Land(const volatile float&, unsigned char); void Start(unsigned); void Update(const volatile unsigned&); void Publish(); }; }
#else
#pragma once
#include <cstddef>

namespace nfs::audio {
using BottomOutWord = unsigned __attribute__((may_alias));
// CARSFX_BottomOut: table 8998EC, allocation 6C at 4F8670.
struct __attribute__((may_alias)) BottomOutSound {
    unsigned table;
    unsigned unk_04;
    unsigned char enabled;
    unsigned char unk_09[3];
    void* levels;
    void* packedParameters;
    void* vehicle;
    void* source;
    unsigned short voiceToken;
    unsigned char unk_1e[6];
    unsigned kind;
    void* single;
    void* transient[3];
    float strengths[3];
    void* auxiliary;
    unsigned char flagAB;
    unsigned char unk_49[3];
    float timerAB;
    unsigned char flagCD;
    unsigned char unk_51[3];
    float timerCD;
    unsigned char flagBC;
    unsigned char unk_59[3];
    float timerBC;
    unsigned char flagDA;
    unsigned char unk_61[3];
    float timerDA;
    unsigned char latch;
    unsigned char unk_69[3];

    BottomOutSound* Construct();
    void Destroy();
    static BottomOutSound* Create(unsigned end);
    BottomOutSound* Delete(const volatile BottomOutWord& flagsCell);
    static unsigned TypeInfo();
    static unsigned TypeName();
    void* Acquire();
    void Release();
    void Land(const volatile BottomOutWord& strengthCell, volatile BottomOutWord& whichCell);
    void Start(volatile BottomOutWord& levelCell);
    void Update(const volatile BottomOutWord& elapsedCell);
    void Publish();
};
using CARSFX_BottomOut = BottomOutSound;
static_assert(sizeof(BottomOutSound) == 0x6c);
static_assert(offsetof(BottomOutSound, levels) == 0xc);
static_assert(offsetof(BottomOutSound, packedParameters) == 0x10);
static_assert(offsetof(BottomOutSound, vehicle) == 0x14);
static_assert(offsetof(BottomOutSound, source) == 0x18);
static_assert(offsetof(BottomOutSound, voiceToken) == 0x1c);
static_assert(offsetof(BottomOutSound, kind) == 0x24);
static_assert(offsetof(BottomOutSound, single) == 0x28);
static_assert(offsetof(BottomOutSound, transient) == 0x2c);
static_assert(offsetof(BottomOutSound, strengths) == 0x38);
static_assert(offsetof(BottomOutSound, auxiliary) == 0x44);
static_assert(offsetof(BottomOutSound, flagAB) == 0x48);
static_assert(offsetof(BottomOutSound, timerAB) == 0x4c);
static_assert(offsetof(BottomOutSound, flagCD) == 0x50);
static_assert(offsetof(BottomOutSound, timerCD) == 0x54);
static_assert(offsetof(BottomOutSound, flagBC) == 0x58);
static_assert(offsetof(BottomOutSound, timerBC) == 0x5c);
static_assert(offsetof(BottomOutSound, flagDA) == 0x60);
static_assert(offsetof(BottomOutSound, timerDA) == 0x64);
static_assert(offsetof(BottomOutSound, latch) == 0x68);
}  // namespace nfs::audio

#endif
