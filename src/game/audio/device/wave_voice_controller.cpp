#include "game/memory/allocation/heap.h"
#include "game/memory/allocation/network_heap.h"
#include "game/audio/mixing/voice_mix_ring.h"
#include "game/net/voice/voice_mix_table.h"
#include "game/audio/device/wave_voice_controller.h"
#include "game/audio/device/audio_decoder_registry.h"
#include <bit>

namespace nfs::sweep50 {
}
namespace nfs::audio {
namespace {
volatile WaveVoiceDeviceState* State(void* device) {
    return static_cast<volatile WaveVoiceDeviceState*>(device);
}
// This word is shared by BOTH input/output selection branches in the native.
struct __attribute__((may_alias)) PlaybackSelection {
    void* handle;
    unsigned selectedDevice;
    int configuredDevice;
};
static_assert(offsetof(PlaybackSelection, configuredDevice) == 8);
volatile PlaybackSelection* Selection(void* device) {
    return reinterpret_cast<volatile PlaybackSelection*>(
        &static_cast<WaveVoiceDeviceState*>(device)->playback);
}
void* Playback(void* device) {
    return &static_cast<WaveVoiceDeviceState*>(device)->playback;
}
void ClearRunFlags(void* device) {
    volatile auto* state = State(device);
    if (state->playback.running == 1) state->playback.running = 0;
    if (state->recording == 1) state->recording = 0;
}
} // namespace

void* WaveVoiceController::AttachIncoming(const volatile Word* input) {
    const int voices = std::bit_cast<int>(static_cast<unsigned>(input[0]));
    if (voices > 30) return nullptr;
    void* const device = ::nfs::memory::AllocateNetworkBlock(sizeof(WaveVoiceDeviceState));
    if (device == nullptr) return nullptr;
    auto* words = static_cast<volatile Word*>(device);
    for (unsigned i = 0; i < sizeof(WaveVoiceDeviceState) / 4; ++i) words[i] = 0;
    volatile auto* state = State(device);
    void* const ring = VoiceMixRing::Create(0x460);
    state->sampleRing = ring;
    if (ring == nullptr) {
        ::nfs::memory::HeapFree(device);
        return nullptr;
    }
    void* const table = ::nfs::net::VoiceMixTable::Create(voices, ring);
    state->routeTable = table;
    if (table == nullptr) {
        void* const freshRing = state->sampleRing;
        ::nfs::memory::HeapFree(freshRing);
        ::nfs::memory::HeapFree(device);
        return nullptr;
    }
    // These three original caller cells are read only after both allocations.
    void* const context = reinterpret_cast<void*>(input[3]);
    auto* const sink = reinterpret_cast<WaveCaptureSink*>(input[1]);
    void* const auxiliary = reinterpret_cast<void*>(input[2]);
    state->context = context;
    state->sink = sink;
    state->auxiliary = auxiliary;
    state->voiceCount = voices;
    state->playback.selectedDevice = ~0u;
    Selection(device)->configuredDevice = -1;
    state->captureSelected = -1;
    state->captureConfigured = -1;
    state->playback.requestedVolume = 90;
    Startup(device);
    return device;
}

void WaveVoiceController::Shutdown(void* device) {
    ClearRunFlags(device);
    WavePlaybackDevice::Close(Playback(device));
    WaveCaptureDevice::Close(device);
}

void WaveVoiceController::Startup(void* device) {
    ClearRunFlags(device);
    void* const playback = Playback(device);
    WavePlaybackDevice::Close(playback);
    WaveCaptureDevice::Close(device);
    State(device)->pending = 0;
    WaveCaptureDevice::Enumerate(device);
    WavePlaybackDevice::Enumerate(playback);
}

void WaveVoiceController::Release(void* device) {
    Shutdown(device);
    void* const table = State(device)->routeTable;
    ::nfs::memory::HeapFree(table);
    void* const ring = State(device)->sampleRing;
    VoiceMixRing::Release(static_cast<VoiceMixRingState*>(ring));
    ::nfs::memory::HeapFree(device);
}

void WaveVoiceController::TickIncoming(const volatile Word* input) {
    void* const device = reinterpret_cast<void*>(input[0]);
    WavePlaybackDevice::Pump(device);
    const int passes = std::bit_cast<int>(static_cast<unsigned>(input[1]));
    WaveCaptureDevice::Pump(device, passes);
}

int WaveVoiceController::SetPropertyIncoming(const volatile Word* input) {
    const unsigned tag = input[1];
    if (tag == 0x63646563u) { // cdec
        void* const device = reinterpret_cast<void*>(input[0]);
        const int voices = State(device)->voiceCount;
        const unsigned codec = input[2];
        AudioDecoderRegistry::Select(codec, voices);
        return -1;
    }
    if (tag == 0x65646576u) { // edev
        void* const device = reinterpret_cast<void*>(input[0]);
        WaveCaptureDevice::Enumerate(device);
        WavePlaybackDevice::Enumerate(Playback(device));
        return 0;
    }
    if (tag == 0x69646576u) { // idev
        void* const device = reinterpret_cast<void*>(input[0]);
        const int selected = std::bit_cast<int>(static_cast<unsigned>(input[2]));
        if (Selection(device)->configuredDevice == selected) return -1;
        WaveCaptureDevice::Close(device);
        const int answer = WaveCaptureDevice::Open(device, static_cast<unsigned>(selected));
        if (answer != 0) return answer;
        State(device)->captureConfigured = selected;
        return 0;
    }
    if (tag == 0x6f646576u) { // odev
        void* const device = reinterpret_cast<void*>(input[0]);
        const int selected = std::bit_cast<int>(static_cast<unsigned>(input[2]));
        if (Selection(device)->configuredDevice == selected) return -1;
        void* const playback = Playback(device);
        Selection(device)->configuredDevice = selected;
        WavePlaybackDevice::Close(playback);
        const int answer = WavePlaybackDevice::Open(playback, static_cast<unsigned>(selected));
        if (answer != 0) return answer;
        Selection(device)->configuredDevice = selected;
        return 0;
    }
    if (tag == 0x6c6f6f70u) { // pool: the native reads only this byte.
        const unsigned char routed = *reinterpret_cast<const volatile unsigned char*>(input + 2);
        void* const device = reinterpret_cast<void*>(input[0]);
        State(device)->routed = routed;
    }
    return -1;
}

int WaveVoiceController::GetProperty(void* device, unsigned tag, int index) {
    if (tag == 0x6e646576u) return 0; // ndev
    if (tag == 0x69646576u) { // idev
        if (index == -1) return static_cast<volatile WaveCaptureState*>(device)->deviceCount;
        if (index < 0 || index >= static_cast<volatile WaveCaptureState*>(device)->deviceCount)
            return -1;
        const unsigned address = reinterpret_cast<unsigned>(device) + 0x11e0u +
                                 static_cast<unsigned>(index) * 0x30u;
        return std::bit_cast<int>(address);
    }
    if (tag == 0x6f646576u) { // odev
        if (index == -1) return State(device)->playback.deviceCount;
        if (index < 0 || index >= State(device)->playback.deviceCount) return -1;
        const unsigned address = reinterpret_cast<unsigned>(device) + 0x2544u +
                                 static_cast<unsigned>(index) * 0x34u;
        return std::bit_cast<int>(address);
    }
    return -1;
}

void WaveVoiceController::ReceiveIncoming(volatile Word* input) {
    void* const device = reinterpret_cast<void*>(input[2]);
    if (State(device)->playback.running != 0) {
        const unsigned packet = input[1];
        const unsigned name = input[0];
        void* const table = State(device)->routeTable;
        // The tail call's three rewritten original cells are visible through aliases.
        input[2] = packet;
        input[1] = name;
        input[0] = reinterpret_cast<unsigned>(table);
        ::nfs::net::VoiceMixTable::Route(
            static_cast<::nfs::net::VoiceMixTableState*>(table),
            reinterpret_cast<const char*>(name), reinterpret_cast<const void*>(packet));
    }
}

void* WaveVoiceController::Send(const void* name, void* device, int add) {
    void* const table = State(device)->routeTable;
    return ::nfs::net::VoiceMixTable::Edit(
        static_cast<::nfs::net::VoiceMixTableState*>(table), static_cast<const char*>(name), add);
}
} // namespace nfs::audio
