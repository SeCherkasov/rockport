#pragma once
#include "game/audio/curves/interpolation_line.h"
#include <cstddef>

namespace nfs::audio {
// Traffic and truck horns share this controller, voice and fade lifecycle.
struct __attribute__((may_alias)) TrafficHornSound {
    unsigned table;
    unsigned unk_04;
    unsigned char enabled;
    unsigned char unk_09[3];
    void* levels;
    void* packedParameters;
    void* car;
    unsigned unk_18;
    unsigned short unk_1c;
    unsigned char unk_1e[6];
    unsigned kind;
    void* controller;
    void* voice;
    float duration;
    float startedAt;
    float restedAt;
    unsigned char forced;
    unsigned char active;
    unsigned char allowed;
    unsigned char unk_3f;
    float nextAttempt;
    unsigned unk_44;
    InterpolationLine fade;
    unsigned char fading;
    unsigned char unk_65[3];
    unsigned unk_68;

    TrafficHornSound* Initialize();
    void Destroy();
    static TrafficHornSound* Create(volatile unsigned& allocationCell, bool truck);
    TrafficHornSound* Delete(const volatile unsigned& flagsCell);
    void AttachController(void* item);
    static unsigned ControllerMask(unsigned item);
    static unsigned TruckController();
    bool HasVoice() const;
    void PublishLimit();
    void ReleaseVoice();
    void EndHonk();
    void FadeIfForced();
    void BeginHonk(const volatile unsigned& levelCell);
    void UpdateState(const volatile unsigned& stepCell);
    void UpdateParameters();
    unsigned char Notices(int index);
    void EmptyUpdate();
    static unsigned TypeInfo(bool truck);
    static unsigned TypeName(bool truck);
};
using CARSFX_TrafficHorn = TrafficHornSound;
static_assert(sizeof(TrafficHornSound) == 0x6c);
static_assert(offsetof(TrafficHornSound, enabled) == 8);
static_assert(offsetof(TrafficHornSound, levels) == 0xc);
static_assert(offsetof(TrafficHornSound, packedParameters) == 0x10);
static_assert(offsetof(TrafficHornSound, car) == 0x14);
static_assert(offsetof(TrafficHornSound, unk_1c) == 0x1c);
static_assert(offsetof(TrafficHornSound, kind) == 0x24);
static_assert(offsetof(TrafficHornSound, controller) == 0x28);
static_assert(offsetof(TrafficHornSound, voice) == 0x2c);
static_assert(offsetof(TrafficHornSound, duration) == 0x30);
static_assert(offsetof(TrafficHornSound, startedAt) == 0x34);
static_assert(offsetof(TrafficHornSound, restedAt) == 0x38);
static_assert(offsetof(TrafficHornSound, forced) == 0x3c);
static_assert(offsetof(TrafficHornSound, active) == 0x3d);
static_assert(offsetof(TrafficHornSound, allowed) == 0x3e);
static_assert(offsetof(TrafficHornSound, nextAttempt) == 0x40);
static_assert(offsetof(TrafficHornSound, fade) == 0x48);
static_assert(offsetof(TrafficHornSound, fading) == 0x64);
static_assert(offsetof(TrafficHornSound, unk_68) == 0x68);
}  // namespace nfs::audio
