#pragma once

#include <cstddef>

namespace nfs::audio {

struct __attribute__((may_alias)) SoundPlaybackTiming {
    float leadMilliseconds;
    unsigned short latencyPeak;
    unsigned short unk_06;
    short estimateCountdown;
    unsigned short unk_0a;
    float maximumLatency;
    float latencyMilliseconds;
    float mixClock;
    unsigned worstService;
};
static_assert(offsetof(SoundPlaybackTiming, latencyMilliseconds) == 0x10);
static_assert(offsetof(SoundPlaybackTiming, worstService) == 0x18);
static_assert(sizeof(SoundPlaybackTiming) == 0x1c);

using AudioLaneLockHook = int (*)();

// SettleVoices reads a signed lane from +2 using the full byte count.
// Counts above six reach the live settings and route bytes in this owner.
struct AudioVoiceLaneStorage {
    AudioLaneLockHook enterHook;
    AudioLaneLockHook leaveHook;
    unsigned char voiceLanes[6][6];
    float levelScale;
    unsigned channelCount;
    unsigned counterSeeds[7];
    unsigned short quarterWave[258];
    SoundPlaybackTiming playback;
    unsigned char mixRoutes[0x4e5];
    unsigned char decodeRoutes[0x103];
};
static_assert(offsetof(AudioVoiceLaneStorage, enterHook) == 0x000);
static_assert(offsetof(AudioVoiceLaneStorage, leaveHook) == 0x004);
static_assert(offsetof(AudioVoiceLaneStorage, voiceLanes) == 0x008);
static_assert(offsetof(AudioVoiceLaneStorage, levelScale) == 0x02c);
static_assert(offsetof(AudioVoiceLaneStorage, channelCount) == 0x030);
static_assert(offsetof(AudioVoiceLaneStorage, counterSeeds) == 0x034);
static_assert(offsetof(AudioVoiceLaneStorage, quarterWave) == 0x050);
static_assert(offsetof(AudioVoiceLaneStorage, playback) == 0x254);
static_assert(offsetof(AudioVoiceLaneStorage, mixRoutes) == 0x270);
static_assert(offsetof(AudioVoiceLaneStorage, decodeRoutes) == 0x755);
static_assert(sizeof(AudioVoiceLaneStorage) == 0x858);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern AudioVoiceLaneStorage audioVoiceLaneStorage;
#else
inline constexpr unsigned kComparisonAudioVoiceLane = 0x0090BCE8u;
#endif

[[gnu::always_inline]] inline AudioVoiceLaneStorage& AudioVoiceLaneState() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return audioVoiceLaneStorage;
#else
    return *reinterpret_cast<AudioVoiceLaneStorage*>(kComparisonAudioVoiceLane);
#endif
}

}  // namespace nfs::audio
