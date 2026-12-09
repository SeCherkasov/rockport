#pragma once

#include "game/audio/curves/interpolation_line.h"
#include <cstddef>

namespace nfs::audio {
struct __attribute__((may_alias)) FrontEndSound {
    unsigned vtable;
    void* hydraulicsVoices[4];
    void* bounceVoices[4];
    void* temporaryVoice;
    void* persistentVoice;
    unsigned unk_2c[6];
    InterpolationLine ramps[6];
    unsigned char unk_ec[6];
    unsigned char unk_f2[2];
    int unk_f4[2];
    void* source;

    void Initialize();
    void Destroy();
    static FrontEndSound* Delete(FrontEndSound* sound, const volatile unsigned char& flags)
        __attribute__((noipa));
    int Play(int number);
    int PlayParameters(void* parameters);
    void SetSource(unsigned sourceWord, unsigned kind);
    void StopToken(unsigned token);
    void EnsureHydraulicsVoice(int kind, unsigned slot);
    void ActivateHydraulicsVoice(unsigned slot);
    void EnsureBounceVoice(int slot);
    void Start();
    unsigned sub_004af800(unsigned unused);

private:
    struct Destruction;
    struct Playback;
    struct VoiceCreation;
    static void ReleaseVoice(void* voice);
    static void DestroyRamps(FrontEndSound* sound);
    static void DestroyVoices(void* payload);
    static void UnwindRamps(void* payload);
    static void PlayVoice(void* payload);
    static void UnwindPlayback(void* payload);
    static void CreateVoice(void* payload);
    static void UnwindVoice(void* payload);
};

static_assert(sizeof(FrontEndSound) == 0x100);
static_assert(offsetof(FrontEndSound, hydraulicsVoices) == 0x4);
static_assert(offsetof(FrontEndSound, bounceVoices) == 0x14);
static_assert(offsetof(FrontEndSound, temporaryVoice) == 0x24);
static_assert(offsetof(FrontEndSound, persistentVoice) == 0x28);
static_assert(offsetof(FrontEndSound, unk_2c) == 0x2c);
static_assert(offsetof(FrontEndSound, ramps) == 0x44);
static_assert(offsetof(FrontEndSound, unk_ec) == 0xec);
static_assert(offsetof(FrontEndSound, unk_f2) == 0xf2);
static_assert(offsetof(FrontEndSound, unk_f4) == 0xf4);
static_assert(offsetof(FrontEndSound, source) == 0xfc);
}  // namespace nfs::audio
