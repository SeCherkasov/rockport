#pragma once
#include "game/audio/capture/wave_capture_device.h"
#include "game/audio/device/wave_playback_device.h"
#include <cstddef>

namespace nfs::audio {
// The full device owns a waveIn half, a waveOut half, and a routing mixer/ring.
struct __attribute__((may_alias)) WaveVoiceDeviceState {
    unsigned unknown00;
    int captureSelected;
    int captureConfigured;
    unsigned char unknown0c[0x1354];
    int recording;
    WavePlaybackState playback;
    int voiceCount;
    unsigned char gain;
    unsigned char unknown26ed[7];
    unsigned pending;
    unsigned unknown26f8;
    unsigned char sinkSequence;
    unsigned char routed;
    unsigned short unknown26fe;
    int passes;
    WaveCaptureSink* sink;
    void* auxiliary;
    void* context;
    unsigned copiedSamples[0x230];
    WaveCapturePacket packet;
    void* routeTable;
    void* sampleRing;
};
static_assert(offsetof(WaveVoiceDeviceState, recording) == 0x1360);
static_assert(offsetof(WaveVoiceDeviceState, playback) == 0x1364);
static_assert(offsetof(WaveVoiceDeviceState, voiceCount) == 0x26e8);
static_assert(offsetof(WaveVoiceDeviceState, pending) == 0x26f4);
static_assert(offsetof(WaveVoiceDeviceState, routed) == 0x26fd);
static_assert(offsetof(WaveVoiceDeviceState, sink) == 0x2704);
static_assert(offsetof(WaveVoiceDeviceState, context) == 0x270c);
static_assert(offsetof(WaveVoiceDeviceState, packet) == 0x2fd0);
static_assert(offsetof(WaveVoiceDeviceState, routeTable) == 0x33dc);
static_assert(offsetof(WaveVoiceDeviceState, sampleRing) == 0x33e0);
static_assert(sizeof(WaveVoiceDeviceState) == 0x33e4);

class WaveVoiceController final {
public:
    static void* Attach(int voices, void* sink, void* auxiliary, void* context);
    static void Release(void* device);
    static void Startup(void* device);
    static void Shutdown(void* device);
    static void Tick(void* device, int passes);
    static int SetProperty(void* device, unsigned tag, int value);
    static int GetProperty(void* device, unsigned tag, int index);
    static void Receive(const char* name, const void* packet, void* device);
    static void* Send(const void* name, void* device, int add);
    static void StartupEntry(); // Original device receiver is ESI, no stack words.
    static void ShutdownEntry();
private:
    using Word = unsigned __attribute__((may_alias));
    static void* AttachIncoming(const volatile Word* input);
    static void TickIncoming(const volatile Word* input);
    static int SetPropertyIncoming(const volatile Word* input);
    static void ReceiveIncoming(volatile Word* input);
};
} // namespace nfs::audio
