#pragma once
#if defined(__x86_64__)
#include "game/audio/vehicle/hybrid_sound_computation.h"
namespace nfs::audio {
struct HybridMotorController : HybridSoundRuntime { void SetRange(); void FeedSamples(); void UpdateSingleMix(); void UpdateDualMix(); void UpdateVolumeRedlining(); void UpdateParameters(); void UpdateMixerOutputs(); };
}
#else
#pragma once

#include "core/original.h"

#include <cstddef>
#include "game/math/sampling/average.h"
#include "game/audio/controllers/sound_controller.h"

namespace nfs::audio {

// HybridMotorController, as its methods read it. Offsets are from the bodies
// at 0x004B4C60, 0x004B4DD0, 0x004BD160, 0x004BD650, 0x004BDC30,
// 0x004C5900. This is the observed 0xd8-byte prefix, not the allocation size.
// Fields at 0x0, 0x24, 0x54, 0x58, 0x5C, 0x60, 0x64, 0x68, 0x6C, 0x70, 0xAC,
// 0xB4 are from the bodies at 0x004B4B00, 0x004B4B60, 0x004B4CA0.
struct __attribute__((may_alias)) HybridMotorController {
    SoundController base;
    unsigned char unk_20[4];
    unsigned field_24;
    void* engine;
    void* shape;
    void* mode;
    float lastRefusedTime;
    int field_38;
    int field_3c;
    int field_40;
    unsigned char pad_44[0x10];
    float field_54;
    float field_58;
    float field_5c;
    float field_60;
    float field_64;
    float field_68;
    float field_6c;
    float field_70;
    int field_74;
    int previousThrottle;
    float field_7c;
    unsigned char field_80;
    unsigned char pad_81[0x1];
    unsigned short leanCountdown;
    math::Average samples;
    unsigned counterDeltaBits;
    unsigned char pad_b0[0x4];
    float lastCounter;
    float field_b8;
    unsigned char pad_bc[0x4];
    float field_c0;
    float field_c4;
    float field_c8;
    int field_cc;
    float field_d0;
    float field_d4;

    // Semantic deletion borrows the flags cell through the destructor call.
    static HybridMotorController* Delete(HybridMotorController* self, const volatile unsigned& flags)
        __attribute__((force_align_arg_pointer, noipa));
    static void ReleaseOwned(HybridMotorController* self) __attribute__((noipa));
    static HybridMotorController* NFS_THISCALL DeleteNative(HybridMotorController* self, unsigned flags)
        __attribute__((force_align_arg_pointer, noipa,
                       optimize("no-optimize-sibling-calls")));

    HybridMotorController* Construct();
    void Destroy();
    void SetRange(unsigned value);
    void AttachController(void* record);
    void UpdateVolumeRedlining();
    void UpdateParameters();
    void UpdateSingleMix();
    void UpdateDualMix();
    void UpdateMixerOutputs();
    int FeedSamples();
};
static_assert(offsetof(HybridMotorController, base) + offsetof(SoundController, vtable) == 0x0);
static_assert(offsetof(HybridMotorController, base) + offsetof(SoundController, output) == 0xc);
static_assert(offsetof(HybridMotorController, base) + offsetof(SoundController, owner) == 0x14);
static_assert(offsetof(HybridMotorController, base) + offsetof(SoundController, car) == 0x18);
static_assert(offsetof(HybridMotorController, field_24) == 0x24);
static_assert(offsetof(HybridMotorController, engine) == 0x28);
static_assert(offsetof(HybridMotorController, shape) == 0x2c);
static_assert(offsetof(HybridMotorController, mode) == 0x30);
static_assert(offsetof(HybridMotorController, lastRefusedTime) == 0x34);
static_assert(offsetof(HybridMotorController, field_38) == 0x38);
static_assert(offsetof(HybridMotorController, field_3c) == 0x3c);
static_assert(offsetof(HybridMotorController, field_40) == 0x40);
static_assert(offsetof(HybridMotorController, field_54) == 0x54);
static_assert(offsetof(HybridMotorController, field_58) == 0x58);
static_assert(offsetof(HybridMotorController, field_5c) == 0x5c);
static_assert(offsetof(HybridMotorController, field_60) == 0x60);
static_assert(offsetof(HybridMotorController, field_64) == 0x64);
static_assert(offsetof(HybridMotorController, field_68) == 0x68);
static_assert(offsetof(HybridMotorController, field_6c) == 0x6c);
static_assert(offsetof(HybridMotorController, field_70) == 0x70);
static_assert(offsetof(HybridMotorController, field_74) == 0x74);
static_assert(offsetof(HybridMotorController, previousThrottle) == 0x78);
static_assert(offsetof(HybridMotorController, field_7c) == 0x7c);
static_assert(offsetof(HybridMotorController, field_80) == 0x80);
static_assert(offsetof(HybridMotorController, leanCountdown) == 0x82);
static_assert(offsetof(HybridMotorController, samples) + offsetof(math::Average, mean) == 0x90);
static_assert(offsetof(HybridMotorController, counterDeltaBits) == 0xac);
static_assert(offsetof(HybridMotorController, lastCounter) == 0xb4);
static_assert(offsetof(HybridMotorController, field_b8) == 0xb8);
static_assert(offsetof(HybridMotorController, field_c0) == 0xc0);
static_assert(offsetof(HybridMotorController, field_c4) == 0xc4);
static_assert(offsetof(HybridMotorController, field_c8) == 0xc8);
static_assert(offsetof(HybridMotorController, field_cc) == 0xcc);
static_assert(offsetof(HybridMotorController, field_d0) == 0xd0);
static_assert(offsetof(HybridMotorController, field_d4) == 0xd4);

static_assert(offsetof(HybridMotorController, samples) == 0x84);
static_assert(sizeof(HybridMotorController) == 0xd8);

}  // namespace nfs::audio

#endif
