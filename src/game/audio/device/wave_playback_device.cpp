#include "game/audio/mixing/voice_mix_ring.h"
#include "game/runtime/security_cookie_storage.h"
#include "game/audio/device/wave_playback_device.h"
#include "game/runtime/diagnostics/stack_cookie.h"
#include "platform/audio.h"
#include "core/fill.h"
#include "core/original_data/shared/objects.h"
#include <bit>

namespace nfs::audio {
namespace {
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
auto* State(unsigned address) { return reinterpret_cast<volatile WavePlaybackState*>(address); }
struct __attribute__((packed)) PlaybackFormat {
    unsigned short tag, channels;
    unsigned rate, bytesPerSecond;
    unsigned short alignment, bits, extra;
};
static_assert(sizeof(PlaybackFormat) == 18);
WavePlaybackBlock* Block(volatile WavePlaybackState* state, unsigned index) {
    return reinterpret_cast<WavePlaybackBlock*>(reinterpret_cast<unsigned>(state)
        + offsetof(WavePlaybackState, blocks) + index * 0x8e0u);
}
}

int WavePlaybackDevice::OpenIncoming(const volatile unsigned* input) {
    const unsigned identifier = input[1];
    void* handle = nullptr;
    PlaybackFormat format{1, 1, 0x2b11, 0x5622, 2, 16, 0};
    if (platform::audio::OpenWaveOutput(&handle, identifier, &format, 0, 0, 0) != 0)
        return -1;
    auto* const headerOwner = State(input[0]);
    void* const preparedHandle = handle;
    bool failed = false;
    for (unsigned index = 0; index != 2; ++index) {
        auto* const block = Block(headerOwner, index);
        auto* const fields = reinterpret_cast<volatile WavePlaybackBlock*>(block);
        fields->data = block->samples;
        fields->bytes = 0x8c0;
        fields->flags = 0;
        fields->loops = 0;
        if (platform::audio::PrepareOutputHeader(preparedHandle, block, 0x20) != 0) {
            failed = true;
            break;
        }
    }
    volatile WavePlaybackState* destination;
    if (failed) {
        platform::audio::CloseWaveOutput(handle);
        destination = State(input[0]);
        handle = nullptr;
    } else {
        destination = State(input[0]);
        const unsigned selected = input[1];
        void* const opened = handle;
        destination->appliedVolume = -1;
        destination->selectedDevice = selected;
        destination->running = 1;
        handle = opened;
    }
    destination->handle = handle;
    return handle != nullptr ? 0 : -2;
}

unsigned WavePlaybackDevice::CloseIncoming(const volatile unsigned* input) {
    auto* const owner = State(input[0]);
    void* const original = owner->handle;
    if (original == nullptr) return 0;
    auto* const reset = platform::audio::CaptureResetOutput();
    reset(original);
    void* const held = owner->handle;
    auto* const unprepare = platform::audio::CaptureUnprepareOutputHeader();
    for (unsigned index = 0; index != 2; ++index)
        unprepare(held, Block(owner, index), 0x20);
    auto* const destination = State(input[0]);
    const unsigned reply = platform::audio::CloseWaveOutput(destination->handle);
    destination->handle = nullptr;
    return reply;
}

void WavePlaybackDevice::EnumerateIncoming(const volatile unsigned* input) {
    const int total = std::bit_cast<int>(platform::audio::OutputDeviceCount());
    int kept = 0;
    if (total > 0) {
        auto* const capabilities = platform::audio::CaptureOutputCapabilities();
        auto* cursor = reinterpret_cast<WavePlaybackCapabilities*>(input[0]
            + offsetof(WavePlaybackState, devices));
        for (int index = 0; index < total && kept < 8; ++index) {
            capabilities(static_cast<unsigned>(index), cursor, 0x34);
            if ((reinterpret_cast<volatile WavePlaybackCapabilities*>(cursor)->formats & 4) != 0) {
                ++kept;
                ++cursor;
            }
        }
    }
    State(input[0])->deviceCount = kept;
}

void WavePlaybackDevice::Pump(void* engine) {
    const unsigned cookie = ::nfs::runtime::SecurityCookieWord();
    auto* const owner = reinterpret_cast<volatile WavePlaybackEngine*>(engine);
    auto* const playback = &owner->playback;
    void* const initialHandle = playback->handle;
    if (initialHandle != nullptr && playback->running == 1) {
        const int wanted = playback->requestedVolume;
        if (playback->appliedVolume != wanted) {
            const unsigned product = std::bit_cast<unsigned>(wanted) * 0xffffu;
            const int level = std::bit_cast<int>(product) / 100;
            const unsigned word = std::bit_cast<unsigned>(level);
            const unsigned both = (word << 16) | word;
            if (platform::audio::OutputVolume(initialHandle, both) == 0)
                playback->appliedVolume = playback->requestedVolume;
        }
        unsigned time[3];
        time[0] = 4;
        const unsigned positioned = platform::audio::OutputPosition(playback->handle, time, 12);
        if (positioned != 0 || std::bit_cast<int>(time[1] - playback->queuedBytes) <= 0) {
            auto* const samples = const_cast<unsigned*>(owner->copiedSamples);
            void* const ring = owner->sampleRing;
            const int got = VoiceMixRing::Drain(static_cast<VoiceMixRingState*>(ring), samples);
            if (got != 0x8c0) {
                ::nfs::FillWords(samples, 0u, 0x8c);
            } else {
                const unsigned copied = std::bit_cast<unsigned>(playback->activeBlock);
                ::nfs::CopyWords(Block(playback, copied)->samples, samples, 0x230);
                const unsigned active = std::bit_cast<unsigned>(playback->activeBlock);
                void* const handle = playback->handle;
                if (platform::audio::WriteOutput(handle, Block(playback, active), 0x20) == 0) {
                    const int previous = playback->activeBlock;
                    const unsigned queued = playback->queuedBytes;
                    playback->queuedBytes = queued + 0x8c0u;
                    playback->activeBlock = previous == 0 ? 1 : 0;
                }
            }
        }
    }
    ::nfs::runtime::StackCookie::CheckNative(cookie);
}

void WavePlaybackDevice::SetVolume(void* engine, int volume) {
    if (volume != -1)
        reinterpret_cast<volatile WavePlaybackEngine*>(engine)->playback.requestedVolume = volume;
}
} // namespace nfs::audio
