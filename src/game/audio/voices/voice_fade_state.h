#pragma once

#include <cstddef>

namespace nfs::audio {

// Both fade operations prove these packed track fields, not a separate lifetime.
struct __attribute__((may_alias)) TimedVoiceFade {
    unsigned startedAt;
    unsigned durationWord;
    short start;
    short target;
    union { unsigned short curveWord; unsigned char curveBytes[2]; };
    unsigned char unk_0e[2];
};

// Borrowed observed prefix through outputVoice+12C, not an allocation size.
// StepFade82D820/StepChannelFade82D9F0 and Service82E510 establish this view.
struct __attribute__((may_alias)) VoiceFadeState {
    unsigned char unk_00[2];
    signed char volumePercent;
    union { signed char currentLevel; unsigned char currentLevelBits; };
    unsigned char unk_04[4];
    unsigned control;
    unsigned char unk_0c[4];
    TimedVoiceFade volumeFade;
    TimedVoiceFade channelFade;
    unsigned char unk_30[0xfc];
    void* outputVoice;

    static void StepVolume(VoiceFadeState* record);
    static void StepChannel(VoiceFadeState* record);

private:
    struct Update;
    void ComputeVolumeStep(Update& update);
    void ComputeChannelStep(Update& update);
    void FinishVolume();
    void FinishChannel(int target);
    void SetVolume(int level);
    void SetChannel(int value);
};

static_assert(sizeof(TimedVoiceFade) == 0x10);
static_assert(offsetof(TimedVoiceFade, startedAt) == 0);
static_assert(offsetof(TimedVoiceFade, durationWord) == 4);
static_assert(offsetof(TimedVoiceFade, start) == 8);
static_assert(offsetof(TimedVoiceFade, target) == 0x0a);
static_assert(offsetof(TimedVoiceFade, curveWord) == 0x0c);
static_assert(offsetof(TimedVoiceFade, curveBytes) == 0x0c);
static_assert(offsetof(TimedVoiceFade, unk_0e) == 0x0e);
static_assert(sizeof(VoiceFadeState) == 0x130);
static_assert(offsetof(VoiceFadeState, volumePercent) == 2);
static_assert(offsetof(VoiceFadeState, currentLevel) == 3);
static_assert(offsetof(VoiceFadeState, currentLevelBits) == 3);
static_assert(offsetof(VoiceFadeState, control) == 8);
static_assert(offsetof(VoiceFadeState, volumeFade) == 0x10);
static_assert(offsetof(VoiceFadeState, channelFade) == 0x20);
static_assert(offsetof(VoiceFadeState, unk_30) == 0x30);
static_assert(offsetof(VoiceFadeState, outputVoice) == 0x12c);

} // namespace nfs::audio
