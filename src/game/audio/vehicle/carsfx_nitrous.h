#pragma once
#if defined(__x86_64__)
#include "game/audio/vehicle/nitrous_sound_computation.h"
namespace nfs::audio {
struct NitrousSound : NitrousSoundRuntime { void UpdateState(); void UpdateVoiceParameters(); void StopEffect(); int PlayEffect(volatile unsigned&); void CreateEngineVoice(); void ReleaseVoices(); };
using CARSFX_Nitrous = NitrousSound;
}
#else
#pragma once

#include <cstddef>
#include "game/audio/curves/interpolation_line.h"

namespace nfs::audio {

struct __attribute__((may_alias)) NitrousSound {
    unsigned table;
    unsigned unk_4;
    unsigned char enabled;
    unsigned char unk_9[3];
    void* levels;
    void* packedParameters;
    void* car;
    void* eligibleCar;
    unsigned short unk_1c;
    unsigned char unk_1e[4];
    unsigned char outputMode;
    unsigned char unk_23;
    unsigned carType;
    void* effectVoice;
    void* engineVoice;
    int state;
    unsigned char unk_34[8];
    void* controller7;
    void* controller2;
    InterpolationLine fade;

    NitrousSound* Initialize();
    void Destroy();
    static NitrousSound* Create(volatile unsigned& allocationCell);
    NitrousSound* Delete(const volatile unsigned& flagsCell);
    static unsigned TypeInfo();
    static unsigned TypeName();
    void AttachController(void* item);
    void SetupCar(void* record);
    void InitSfx();
    void ReleaseVoices();
    void StopEffect();
    int PlayEffect(volatile unsigned& modeCell);
    void BeginEffect(unsigned kind);
    void CreateEngineVoice();
    void UpdateState();
    void UpdateVoiceParameters();

private:
    static void ReleaseNode(void* node);
    static int GatedLowHalf(void* packed);
    static int Clamp(int value, int high);
};
using CARSFX_Nitrous = NitrousSound;

static_assert(sizeof(NitrousSound) == 0x60);
static_assert(offsetof(NitrousSound, enabled) == 8);
static_assert(offsetof(NitrousSound, levels) == 0xc);
static_assert(offsetof(NitrousSound, packedParameters) == 0x10);
static_assert(offsetof(NitrousSound, car) == 0x14);
static_assert(offsetof(NitrousSound, eligibleCar) == 0x18);
static_assert(offsetof(NitrousSound, outputMode) == 0x22);
static_assert(offsetof(NitrousSound, carType) == 0x24);
static_assert(offsetof(NitrousSound, effectVoice) == 0x28);
static_assert(offsetof(NitrousSound, engineVoice) == 0x2c);
static_assert(offsetof(NitrousSound, state) == 0x30);
static_assert(offsetof(NitrousSound, controller7) == 0x3c);
static_assert(offsetof(NitrousSound, controller2) == 0x40);
static_assert(offsetof(NitrousSound, fade) == 0x44);
static_assert(offsetof(NitrousSound, fade) + offsetof(InterpolationLine, value) == 0x58);

}  // namespace nfs::audio

#endif
