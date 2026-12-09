#pragma once
#if defined(__x86_64__)
#include "game/audio/vehicle/precollision_sound_computation.h"
namespace nfs::audio {
struct PreCollisionSound : PreCollisionRuntime {
    void InitializeEffect();
    void OnBarrier(void* subject);
    void OnBarrierHit(void* subject);
    void UpdateState(unsigned stepWord);
    void UpdateParameters();
};
}
#else

#include "game/audio/curves/interpolation_line.h"
#include <cstddef>

namespace nfs::audio {
// The pre-collision whoosh owns its wrapper, fade line and two barrier listeners.
struct __attribute__((may_alias)) PreCollisionSound {
    unsigned table;
    unsigned unk_04;
    unsigned char enabled;
    unsigned char unk_09[3];
    void* levels;
    void* packedParameters;
    void* car;
    void* unk_18;
    unsigned short unk_1c;
    unsigned char unk_1e[6];
    unsigned unk_24;
    unsigned char touched;
    unsigned char running;
    unsigned char fading;
    unsigned char unk_2b;
    float elapsed;
    float cooldown;
    InterpolationLine fade;
    void* wrapper;
    unsigned barrierListener;
    unsigned hitListener;

    PreCollisionSound* Initialize();
    void Destroy();
    static PreCollisionSound* Create(volatile unsigned& allocationCell);
    PreCollisionSound* Delete(const volatile unsigned& flagsCell);
    void InitializeEffect();
    void OnBarrier(void* message);
    void OnBarrierHit(void* message);
    void UpdateState(volatile unsigned& stepCell);
    void UpdateParameters();
    static unsigned TypeInfo();
    static unsigned TypeName();
};
static_assert(sizeof(PreCollisionSound) == 0x5c);
static_assert(offsetof(PreCollisionSound, enabled) == 8);
static_assert(offsetof(PreCollisionSound, levels) == 0xc);
static_assert(offsetof(PreCollisionSound, packedParameters) == 0x10);
static_assert(offsetof(PreCollisionSound, car) == 0x14);
static_assert(offsetof(PreCollisionSound, unk_1c) == 0x1c);
static_assert(offsetof(PreCollisionSound, unk_24) == 0x24);
static_assert(offsetof(PreCollisionSound, touched) == 0x28);
static_assert(offsetof(PreCollisionSound, running) == 0x29);
static_assert(offsetof(PreCollisionSound, fading) == 0x2a);
static_assert(offsetof(PreCollisionSound, elapsed) == 0x2c);
static_assert(offsetof(PreCollisionSound, cooldown) == 0x30);
static_assert(offsetof(PreCollisionSound, fade) == 0x34);
static_assert(offsetof(PreCollisionSound, wrapper) == 0x50);
static_assert(offsetof(PreCollisionSound, barrierListener) == 0x54);
static_assert(offsetof(PreCollisionSound, hitListener) == 0x58);
}  // namespace nfs::audio
#endif
