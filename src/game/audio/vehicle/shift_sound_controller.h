#if defined(__x86_64__)
#include "game/audio/vehicle/shift_sound_native.h"
#else
#pragma once

#include <cstddef>
#include "game/audio/controllers/sound_controller.h"
#include "game/audio/curves/interpolation_line.h"

namespace nfs::audio {
using ShiftSoundRamp = InterpolationLine;

// 0x168-byte allocation: constructor 0x004b3560, state machine 0x004c4db0.
struct __attribute__((may_alias)) ShiftSoundController {
    SoundController base;
    unsigned char unk_20[4];
    int channel;
    void* voice;
    unsigned char expired;
    unsigned char upStarted;
    unsigned char engaged;
    unsigned char unk_2f;
    unsigned char unk_30;
    unsigned char neutral;
    unsigned char throttleRaised;
    unsigned char unk_33;
    void* pattern;
    int state;
    int enteredState;
    int postPitch;
    unsigned postPitchTarget;
    unsigned unk_48;
    unsigned unk_4c;
    int postLevel;
    unsigned postLevelTarget;
    unsigned char timeoutActive;
    unsigned char unk_59[3];
    int unk_5c;
    float deadline;
    unsigned stamp;
    float initialRpm;
    ShiftSoundRamp levelRamp;
    ShiftSoundRamp rpmRamp;
    ShiftSoundRamp engageRamp;
    struct Graph {
        void* points;
        unsigned count;
    } graph;
    // The final graph pair shares the duration and the word at 0xFC.
    union {
        float graphPoints[14];
        struct {
            float unk_c8[12];
            float curveDuration;
            unsigned unk_fc;
        };
    };
    float elapsedMilliseconds;
    unsigned char curveIndex;
    unsigned char unk_105;
    unsigned short referenceRpm;
    int lastThrottleTick;
    int channelParity;
    ShiftSoundRamp postLevelRamp;
    ShiftSoundRamp postPitchRamp;
    int postActive;
    ShiftSoundRamp rpmFallRamp;

    ShiftSoundController* Construct();
    void Destroy();
    int IsActive() const;
    void PublishRanges();
    void AttachSource(unsigned* source);
    void Reset();
    void ClearPostEffects();
    void FinishShift();
    void BeginUpShift();
    void BeginDownShift();
    void AdvanceRpm(unsigned step);
    void AdvanceLevel(unsigned step);
    void AdvancePostEffects(unsigned step);
    void SeedPostEffects();
    void Update(unsigned step);
    void UpdateState(unsigned step);
    static void FillGraph(void* source, float* out, int count, float first, float second);

private:
    void StartRamp(ShiftSoundRamp& ramp, unsigned from, unsigned to, unsigned length,
                   unsigned shape);
    void Retune(float key);
    void WatchThrottle(void* engine);
    void Engage(unsigned step);
    void Disengage(unsigned step, float scaled, float elapsed);
    void BeginRpmRise();
    void BeginRpmFall();
    void Settle();
    void* EngineState() const;
    void* PatternLayout() const;
};

static_assert(offsetof(ShiftSoundController, unk_20) == 0x20);
static_assert(offsetof(ShiftSoundController, channel) == 0x24);
static_assert(offsetof(ShiftSoundController, voice) == 0x28);
static_assert(offsetof(ShiftSoundController, expired) == 0x2c);
static_assert(offsetof(ShiftSoundController, upStarted) == 0x2d);
static_assert(offsetof(ShiftSoundController, engaged) == 0x2e);
static_assert(offsetof(ShiftSoundController, unk_2f) == 0x2f);
static_assert(offsetof(ShiftSoundController, unk_30) == 0x30);
static_assert(offsetof(ShiftSoundController, neutral) == 0x31);
static_assert(offsetof(ShiftSoundController, throttleRaised) == 0x32);
static_assert(offsetof(ShiftSoundController, pattern) == 0x34);
static_assert(offsetof(ShiftSoundController, state) == 0x38);
static_assert(offsetof(ShiftSoundController, enteredState) == 0x3c);
static_assert(offsetof(ShiftSoundController, postPitch) == 0x40);
static_assert(offsetof(ShiftSoundController, postPitchTarget) == 0x44);
static_assert(offsetof(ShiftSoundController, unk_48) == 0x48);
static_assert(offsetof(ShiftSoundController, unk_4c) == 0x4c);
static_assert(offsetof(ShiftSoundController, postLevel) == 0x50);
static_assert(offsetof(ShiftSoundController, postLevelTarget) == 0x54);
static_assert(offsetof(ShiftSoundController, timeoutActive) == 0x58);
static_assert(offsetof(ShiftSoundController, unk_5c) == 0x5c);
static_assert(offsetof(ShiftSoundController, deadline) == 0x60);
static_assert(offsetof(ShiftSoundController, stamp) == 0x64);
static_assert(offsetof(ShiftSoundController, initialRpm) == 0x68);
static_assert(offsetof(ShiftSoundController, levelRamp.elapsed) == 0x6c);
static_assert(offsetof(ShiftSoundController, levelRamp.duration) == 0x70);
static_assert(offsetof(ShiftSoundController, levelRamp.from) == 0x74);
static_assert(offsetof(ShiftSoundController, levelRamp.to) == 0x78);
static_assert(offsetof(ShiftSoundController, levelRamp.shape) == 0x7c);
static_assert(offsetof(ShiftSoundController, levelRamp.value) == 0x80);
static_assert(offsetof(ShiftSoundController, levelRamp.complete) == 0x84);
static_assert(offsetof(ShiftSoundController, rpmRamp.elapsed) == 0x88);
static_assert(offsetof(ShiftSoundController, rpmRamp.duration) == 0x8c);
static_assert(offsetof(ShiftSoundController, rpmRamp.from) == 0x90);
static_assert(offsetof(ShiftSoundController, rpmRamp.to) == 0x94);
static_assert(offsetof(ShiftSoundController, rpmRamp.shape) == 0x98);
static_assert(offsetof(ShiftSoundController, rpmRamp.value) == 0x9c);
static_assert(offsetof(ShiftSoundController, rpmRamp.complete) == 0xa0);
static_assert(offsetof(ShiftSoundController, engageRamp.elapsed) == 0xa4);
static_assert(offsetof(ShiftSoundController, engageRamp.duration) == 0xa8);
static_assert(offsetof(ShiftSoundController, engageRamp.from) == 0xac);
static_assert(offsetof(ShiftSoundController, engageRamp.to) == 0xb0);
static_assert(offsetof(ShiftSoundController, engageRamp.shape) == 0xb4);
static_assert(offsetof(ShiftSoundController, engageRamp.value) == 0xb8);
static_assert(offsetof(ShiftSoundController, engageRamp.complete) == 0xbc);
static_assert(offsetof(ShiftSoundController, graph) == 0xc0);
static_assert(offsetof(ShiftSoundController, graph.count) == 0xc4);
static_assert(offsetof(ShiftSoundController, graphPoints) == 0xc8);
static_assert(offsetof(ShiftSoundController, curveDuration) == 0xf8);
static_assert(offsetof(ShiftSoundController, unk_fc) == 0xfc);
static_assert(offsetof(ShiftSoundController, elapsedMilliseconds) == 0x100);
static_assert(offsetof(ShiftSoundController, curveIndex) == 0x104);
static_assert(offsetof(ShiftSoundController, referenceRpm) == 0x106);
static_assert(offsetof(ShiftSoundController, lastThrottleTick) == 0x108);
static_assert(offsetof(ShiftSoundController, channelParity) == 0x10c);
static_assert(offsetof(ShiftSoundController, postLevelRamp.elapsed) == 0x110);
static_assert(offsetof(ShiftSoundController, postLevelRamp.duration) == 0x114);
static_assert(offsetof(ShiftSoundController, postLevelRamp.from) == 0x118);
static_assert(offsetof(ShiftSoundController, postLevelRamp.to) == 0x11c);
static_assert(offsetof(ShiftSoundController, postLevelRamp.shape) == 0x120);
static_assert(offsetof(ShiftSoundController, postLevelRamp.value) == 0x124);
static_assert(offsetof(ShiftSoundController, postLevelRamp.complete) == 0x128);
static_assert(offsetof(ShiftSoundController, postPitchRamp.elapsed) == 0x12c);
static_assert(offsetof(ShiftSoundController, postPitchRamp.duration) == 0x130);
static_assert(offsetof(ShiftSoundController, postPitchRamp.from) == 0x134);
static_assert(offsetof(ShiftSoundController, postPitchRamp.to) == 0x138);
static_assert(offsetof(ShiftSoundController, postPitchRamp.shape) == 0x13c);
static_assert(offsetof(ShiftSoundController, postPitchRamp.value) == 0x140);
static_assert(offsetof(ShiftSoundController, postPitchRamp.complete) == 0x144);
static_assert(offsetof(ShiftSoundController, postActive) == 0x148);
static_assert(offsetof(ShiftSoundController, rpmFallRamp.elapsed) == 0x14c);
static_assert(offsetof(ShiftSoundController, rpmFallRamp.duration) == 0x150);
static_assert(offsetof(ShiftSoundController, rpmFallRamp.from) == 0x154);
static_assert(offsetof(ShiftSoundController, rpmFallRamp.to) == 0x158);
static_assert(offsetof(ShiftSoundController, rpmFallRamp.shape) == 0x15c);
static_assert(offsetof(ShiftSoundController, rpmFallRamp.value) == 0x160);
static_assert(offsetof(ShiftSoundController, rpmFallRamp.complete) == 0x164);
static_assert(sizeof(ShiftSoundController) == 0x168);
}  // namespace nfs::audio

#endif
