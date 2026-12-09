#pragma once
#include "core/original.h"
#include "game/audio/device/wave_header_batch.h"
#include <cstddef>

namespace nfs::audio {
using WaveCaptureSink = void(void*, int, void*, unsigned);
using WaveCaptureBlock = WaveAudioBlock;
static_assert(sizeof(WaveCaptureBlock) == 0x8e0);
struct __attribute__((may_alias)) WaveCaptureCapabilities {
    unsigned char unknown00[0x28];
    unsigned char formats;
    unsigned char unknown29[7];
};
static_assert(sizeof(WaveCaptureCapabilities) == 0x30);
struct __attribute__((may_alias)) WaveCapturePacket {
    int bytes;
    unsigned unknown04;
    unsigned char sequence;
    unsigned char payload[0x403];
};
static_assert(sizeof(WaveCapturePacket) == 0x40c);
struct __attribute__((may_alias)) WaveCaptureState {
    void* handle;
    unsigned selectedDevice;
    unsigned unknown08;
    int preparedFormat;
    unsigned unknown10;
    WaveCaptureBlock blocks[2];
    int activeBlock;
    WaveCaptureCapabilities devices[8];
    int deviceCount;
    unsigned capturedBytes;
    int recording;
    unsigned char unknown1364[0x1388];
    unsigned char gain;
    unsigned char unknown26ed[7];
    unsigned pending;
    unsigned unknown26f8;
    unsigned char sinkSequence;
    unsigned char routed;
    unsigned short unknown26fe;
    int passes;
    WaveCaptureSink* sink;
    unsigned unknown2708;
    void* context;
    unsigned copiedSamples[0x230];
    WaveCapturePacket packet;
    void* routeTable;
};
static_assert(offsetof(WaveCaptureState, blocks) == 0x14);
static_assert(offsetof(WaveCaptureState, activeBlock) == 0x11d4);
static_assert(offsetof(WaveCaptureState, deviceCount) == 0x1358);
static_assert(offsetof(WaveCaptureState, recording) == 0x1360);
static_assert(offsetof(WaveCaptureState, gain) == 0x26ec);
static_assert(offsetof(WaveCaptureState, pending) == 0x26f4);
static_assert(offsetof(WaveCaptureState, passes) == 0x2700);
static_assert(offsetof(WaveCaptureState, copiedSamples) == 0x2710);
static_assert(offsetof(WaveCaptureState, packet) == 0x2fd0);
static_assert(offsetof(WaveCaptureState, routeTable) == 0x33dc);

// The waveIn half of the voice device owns two prepared capture blocks.
class WaveCaptureDevice final {
public:
    static int Open(void* device, unsigned identifier);
    static unsigned Close(void* device);
    static void Enumerate(void* device);
    static void Pump(void* device, int passes);
    static void SetGain(void* device, int gain);
private:
    static int OpenIncoming(const volatile unsigned* input);
    static unsigned CloseIncoming(const volatile unsigned* input);
    static void EnumerateIncoming(const volatile unsigned* input);
    static void PumpIncoming(const volatile unsigned* input);
};
} // namespace nfs::audio
