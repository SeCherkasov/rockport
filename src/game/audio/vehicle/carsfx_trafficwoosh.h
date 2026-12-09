#if defined(__x86_64__)
#pragma once
#include "game/audio/vehicle/traffic_woosh_computation.h"
namespace nfs::audio { struct TrafficWooshSound : TrafficWooshRuntime { math::Calculation RelativeSpeed(); void TryStart(); void PlaySelected(void*, int); void Update(); void PublishParameters(StitchEffectVoice*); }; }
#else
#pragma once

#include <cstddef>

namespace nfs::audio {

// CARSFX_TrafficWoosh: allocation 4F85E0, own table 8998B0 (15 slots).
struct TrafficWooshSound {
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
    void* wrapper;
    float lastStart;

    TrafficWooshSound* Initialize();
    static TrafficWooshSound* Create(unsigned end);
    void Destroy();
    TrafficWooshSound* Delete(const volatile unsigned& flagsCell);
    void ReleaseWrapper();
    static unsigned TypeInfo();
    static unsigned TypeName();
    unsigned EffectKind();
    int HasNearby();
    long double RelativeSpeed();
    void TryStart();
    void PlaySelected(void* stitch, int index);
    void Update();
    void PublishParameters(void* heldWrapper);
};
static_assert(sizeof(TrafficWooshSound) == 0x30);
static_assert(offsetof(TrafficWooshSound, enabled) == 8);
static_assert(offsetof(TrafficWooshSound, levels) == 0xc);
static_assert(offsetof(TrafficWooshSound, packedParameters) == 0x10);
static_assert(offsetof(TrafficWooshSound, car) == 0x14);
static_assert(offsetof(TrafficWooshSound, unk_1c) == 0x1c);
static_assert(offsetof(TrafficWooshSound, kind) == 0x24);
static_assert(offsetof(TrafficWooshSound, wrapper) == 0x28);
static_assert(offsetof(TrafficWooshSound, lastStart) == 0x2c);
using CARSFX_TrafficWoosh = TrafficWooshSound;

}  // namespace nfs::audio

#endif
