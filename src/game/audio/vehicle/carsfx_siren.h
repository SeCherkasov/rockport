#pragma once

#include <cstddef>

namespace nfs::audio {

// CARSFX_Siren: allocation 4F8750, own table 899954 (13 slots).
struct SirenSound {
    unsigned table;
    unsigned unk_04;
    unsigned char enabled;
    unsigned char pad_09[3];
    void* levels;
    void* packedParameters;
    void* car;
    unsigned unk_18;
    unsigned short unk_1c;
    unsigned char pad_1e[6];
    unsigned kind;
    void* voice;
    float timer;
    unsigned char lowSpeed;
    unsigned char pad_31[3];
    unsigned stamp;
    int currentState;
    int previousState;

    SirenSound* Initialize();
    static SirenSound* Create(unsigned end);
    void Destroy();
    SirenSound* Delete(const volatile unsigned& flagsCell);
    void ReleaseVoice();
    void InitializeSfx();
    void UpdateActivation();
    int StepTimer(const volatile unsigned& stepCell);
    void Process();
    void PublishParameters(void* heldNode);
    void AdvanceState(volatile unsigned& savedCell);
    static unsigned TypeInfo();
    static unsigned TypeName();
    static unsigned Controller();
    static void AttachController();
};
static_assert(sizeof(SirenSound) == 0x40);
static_assert(offsetof(SirenSound, enabled) == 8);
static_assert(offsetof(SirenSound, levels) == 0xc);
static_assert(offsetof(SirenSound, packedParameters) == 0x10);
static_assert(offsetof(SirenSound, car) == 0x14);
static_assert(offsetof(SirenSound, unk_1c) == 0x1c);
static_assert(offsetof(SirenSound, kind) == 0x24);
static_assert(offsetof(SirenSound, voice) == 0x28);
static_assert(offsetof(SirenSound, timer) == 0x2c);
static_assert(offsetof(SirenSound, lowSpeed) == 0x30);
static_assert(offsetof(SirenSound, stamp) == 0x34);
static_assert(offsetof(SirenSound, currentState) == 0x38);
static_assert(offsetof(SirenSound, previousState) == 0x3c);
using CARSFX_Siren = SirenSound;

}  // namespace nfs::audio
