#pragma once

#include "game/math/sampling/average.h"

namespace nfs::audio {

// Hysteresis with independently timed activation and release.
struct __attribute__((may_alias)) SoundStateTrigger {
    float releaseThreshold;
    float activationThreshold;
    float activationDelay;
    float releaseDelay;
    float gain;
    math::Average samples;
    unsigned char active;
    unsigned char unk_3d[3];
    float delayRemaining;
    float holdRemaining;
    float lastValue;

    SoundStateTrigger* Construct();
    void Initialize(const unsigned& capacityWord);
    void Update(unsigned sampleBits, unsigned elapsedBits);
    void Activate();
    void Deactivate();
};

#if !defined(__x86_64__)
static_assert(sizeof(SoundStateTrigger) == 0x4c);
static_assert(offsetof(SoundStateTrigger, samples) == 0x14);
static_assert(offsetof(SoundStateTrigger, active) == 0x3c);
static_assert(offsetof(SoundStateTrigger, delayRemaining) == 0x40);
static_assert(offsetof(SoundStateTrigger, holdRemaining) == 0x44);
static_assert(offsetof(SoundStateTrigger, lastValue) == 0x48);
#endif

}  // namespace nfs::audio
