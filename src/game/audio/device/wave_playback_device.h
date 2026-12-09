#pragma once
#include "core/original.h"
#include "game/audio/device/wave_header_batch.h"
#include <cstddef>

namespace nfs::audio {
using WavePlaybackBlock = WaveAudioBlock;
static_assert(sizeof(WavePlaybackBlock) == 0x8e0);
struct __attribute__((may_alias)) WavePlaybackCapabilities {
    unsigned char unknown00[0x28];
    unsigned char formats;
    unsigned char unknown29[11];
};
static_assert(sizeof(WavePlaybackCapabilities) == 0x34);
struct __attribute__((may_alias)) WavePlaybackState {
    void* handle;
    unsigned selectedDevice;
    unsigned unknown08;
    int appliedVolume;
    int requestedVolume;
    WavePlaybackBlock blocks[2];
    int activeBlock;
    WavePlaybackCapabilities devices[8];
    int deviceCount;
    unsigned queuedBytes;
    int running;
};
static_assert(offsetof(WavePlaybackState, appliedVolume) == 0x0c);
static_assert(offsetof(WavePlaybackState, requestedVolume) == 0x10);
static_assert(offsetof(WavePlaybackState, blocks) == 0x14);
static_assert(offsetof(WavePlaybackState, activeBlock) == 0x11d4);
static_assert(offsetof(WavePlaybackState, devices) == 0x11d8);
static_assert(offsetof(WavePlaybackState, deviceCount) == 0x1378);
static_assert(offsetof(WavePlaybackState, queuedBytes) == 0x137c);
static_assert(offsetof(WavePlaybackState, running) == 0x1380);
struct __attribute__((may_alias)) WavePlaybackEngine {
    unsigned char unknown00[0x1364];
    WavePlaybackState playback;
    unsigned char unknown26e8[0x28];
    unsigned copiedSamples[0x230];
    unsigned char unknown2fd0[0x410];
    void* sampleRing;
};
static_assert(offsetof(WavePlaybackEngine, playback) == 0x1364);
static_assert(offsetof(WavePlaybackEngine, copiedSamples) == 0x2710);
static_assert(offsetof(WavePlaybackEngine, sampleRing) == 0x33e0);

// Owns the waveOut half at engine +0x1364 and its two prepared blocks.
class WavePlaybackDevice final {
public:
    static int Open(void* playback, unsigned identifier);
    static unsigned Close(void* playback);
    static void Enumerate(void* playback);
    static void Pump(void* engine);
    static void SetVolume(void* engine, int volume);
    static void PumpEntry(); // Original no-stack entry receives the engine in EBX.
private:
    static int OpenIncoming(const volatile unsigned* input);
    static unsigned CloseIncoming(const volatile unsigned* input);
    static void EnumerateIncoming(const volatile unsigned* input);
};
} // namespace nfs::audio
