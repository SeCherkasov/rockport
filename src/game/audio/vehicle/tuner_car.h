#pragma once

#include <cstddef>

#include "game/audio/vehicle/eax_car.h"

namespace nfs::audio {

struct __attribute__((may_alias)) TunerCar {
    EaxCar base;
    unsigned char unk_120[8];
    unsigned char unk_128;
    unsigned char unk_129[3];
    unsigned unk_12c;
    unsigned char unk_130;
    unsigned char unk_131[3];
    unsigned unk_134;
    unsigned char unk_138;
    unsigned char unk_139;
    unsigned char unk_13a[6];

    TunerCar* Initialize();
    void Destroy();
    static TunerCar* Delete(TunerCar* sound, const volatile unsigned char& flags)
        __attribute__((noipa));
    static TunerCar* Create(int variant);
    int HandleMessage(unsigned message, unsigned value, unsigned extra);
    void Update(unsigned stepWord);
    void ReadAnchoredPair();
    int ResetUnkCC();
};

static_assert(sizeof(TunerCar) == 0x140);
static_assert(offsetof(TunerCar, base) == 0x00);
static_assert(offsetof(TunerCar, unk_120) == 0x120);
static_assert(offsetof(TunerCar, unk_128) == 0x128);
static_assert(offsetof(TunerCar, unk_12c) == 0x12c);
static_assert(offsetof(TunerCar, unk_130) == 0x130);
static_assert(offsetof(TunerCar, unk_134) == 0x134);
static_assert(offsetof(TunerCar, unk_138) == 0x138);
static_assert(offsetof(TunerCar, unk_139) == 0x139);

}  // namespace nfs::audio
