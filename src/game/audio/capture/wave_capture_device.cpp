#include "game/net/voice/voice_mix_table.h"
#include "game/runtime/security_cookie_storage.h"
#include "platform/imports.h"
#include "game/audio/capture/wave_capture_device.h"
#include "game/audio/device/audio_decoder_registry.h"
#include "game/runtime/diagnostics/stack_cookie.h"
#include "platform/audio.h"
#include "core/fill.h"
#include "core/original_data/shared/objects.h"
#include <bit>

namespace nfs::audio {
namespace {
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
auto* State(unsigned address) { return reinterpret_cast<volatile WaveCaptureState*>(address); }
struct __attribute__((packed)) CaptureFormat {
    unsigned short tag, channels;
    unsigned rate, bytesPerSecond;
    unsigned short alignment, bits, extra;
};
static_assert(sizeof(CaptureFormat) == 18);
using Capabilities = unsigned NFS_STDCALL(unsigned, void*, unsigned);
WaveCaptureBlock* Block(volatile WaveCaptureState* state, unsigned index) {
    return reinterpret_cast<WaveCaptureBlock*>(reinterpret_cast<unsigned>(state) + 0x14u + index * 0x8e0u);
}
}

int WaveCaptureDevice::OpenIncoming(const volatile unsigned* input) {
    const unsigned identifier = input[1];
    void* handle = nullptr;
    CaptureFormat format{1, 1, 0x2b11, 0x5622, 2, 16, 0};
    if (platform::audio::OpenWaveCapture(&handle, identifier, &format, 0, 0, 0) != 0)
        return -1;
    auto* const headerOwner = State(input[0]);
    void* const preparedHandle = handle;
    bool failed = false;
    for (unsigned i = 0; i != 2; ++i) {
        auto* const block = Block(headerOwner, i);
        auto* const fields = reinterpret_cast<volatile WaveCaptureBlock*>(block);
        fields->data = block->samples;
        fields->bytes = 0x8c0;
        fields->flags = 0;
        fields->loops = 0;
        if (platform::audio::PrepareCaptureHeader(preparedHandle, block, 0x20) != 0) {
            failed = true;
            break;
        }
    }
    volatile WaveCaptureState* destination;
    if (failed) {
        platform::audio::CloseWaveCapture(handle);
        destination = State(input[0]);
        handle = nullptr;
    } else {
        destination = State(input[0]);
        const unsigned selected = input[1];
        void* const opened = handle;
        destination->preparedFormat = -1;
        destination->selectedDevice = selected;
        handle = opened;
    }
    destination->handle = handle;
    return handle != nullptr ? 0 : -2;
}

unsigned WaveCaptureDevice::CloseIncoming(const volatile unsigned* input) {
    auto* const owner = State(input[0]);
    void* const original = owner->handle;
    if (original == nullptr) return 0;
    auto* const reset = platform::audio::CaptureResetCapture();
    reset(original);
    void* const held = owner->handle;
    auto* const unprepare = platform::audio::CaptureUnprepareCaptureHeader();
    for (unsigned i = 0; i != 2; ++i) unprepare(held, Block(owner, i), 0x20);
    auto* const destination = State(input[0]);
    const unsigned reply = platform::audio::CloseWaveCapture(destination->handle);
    destination->handle = nullptr;
    return reply;
}

void WaveCaptureDevice::EnumerateIncoming(const volatile unsigned* input) {
    const int total = std::bit_cast<int>(platform::audio::CaptureDeviceCount());
    int kept = 0;
    if (total > 0) {
        auto* const capabilities = *reinterpret_cast<Capabilities* volatile*>(NFS_IMPORT_AT(waveInGetDevCapsA));
        const unsigned first = input[0] + offsetof(WaveCaptureState, devices);
        auto* cursor = reinterpret_cast<WaveCaptureCapabilities*>(first);
        for (int index = 0; index < total && kept < 8; ++index) {
            capabilities(static_cast<unsigned>(index), cursor, 0x30);
            if ((reinterpret_cast<volatile WaveCaptureCapabilities*>(cursor)->formats & 4) != 0) {
                ++kept;
                ++cursor;
            }
        }
    }
    State(input[0])->deviceCount = kept;
}

void WaveCaptureDevice::PumpIncoming(const volatile unsigned* input) {
    const unsigned cookie = ::nfs::runtime::SecurityCookieWord();
    auto* const owner = State(input[0]);
    void* const initialHandle = owner->handle;
    auto* const packet = const_cast<WaveCapturePacket*>(&owner->packet);
    if (initialHandle != nullptr) {
        const int recording = owner->recording;
        const unsigned char gain = owner->gain;
        if (recording == 1) {
            if (gain == 0) {
                platform::audio::StopCapture(initialHandle);
                owner->recording = 0;
            }
            unsigned time[3];
            time[0] = 4;
            platform::audio::CapturePosition(owner->handle, time, 12);
            const unsigned index = std::bit_cast<unsigned>(owner->activeBlock);
            auto* const block = Block(owner, index);
            void* const queuedHandle = owner->handle;
            ::nfs::CopyWords(const_cast<unsigned*>(owner->copiedSamples), block->samples, 0x230);
            if (platform::audio::QueueCapture(queuedHandle, block, 0x20) == 0) {
                const int active = owner->activeBlock;
                const unsigned bytes = owner->capturedBytes;
                owner->capturedBytes = bytes + 0x8c0;
                owner->activeBlock = active == 0 ? 1 : 0;
                void* const encoded = packet->payload;
                const int size = AudioDecoderRegistry::Prepare(encoded,
                    const_cast<unsigned*>(owner->copiedSamples), 0x460);
                if (owner->routed != 0) {
                    owner->packet.bytes = size;
                    const unsigned char sequence = owner->packet.sequence;
                    owner->packet.sequence = static_cast<unsigned char>(sequence + 1u);
                    void* const table = owner->routeTable;
                    ::nfs::net::VoiceMixTable::Route(static_cast<::nfs::net::VoiceMixTableState*>(table),
                        reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel)), packet);
                    owner->pending = 0;
                } else {
                    const unsigned char sequence = owner->sinkSequence;
                    owner->sinkSequence = static_cast<unsigned char>(sequence + 1u);
                    void* const context = owner->context;
                    auto* const sink = owner->sink;
                    sink(encoded, size, context, sequence);
                    const unsigned passes = input[1];
                    owner->passes = std::bit_cast<int>(passes);
                    owner->pending = 0;
                }
            }
        } else if (gain == 1) {
            if (platform::audio::StartCapture(initialHandle) == 0) owner->recording = 1;
            void* const firstHandle = owner->handle;
            auto* const queue = platform::audio::CaptureQueueCapture();
            queue(firstHandle, Block(owner, 0), 0x20);
            queue(owner->handle, Block(owner, 1), 0x20);
            owner->activeBlock = 0;
            owner->capturedBytes = 0;
            AudioDecoderRegistry::Flush();
            owner->pending = 0;
        }
    }
    ::nfs::runtime::StackCookie::CheckNative(cookie);
}

void WaveCaptureDevice::SetGain(void* device, int gain) {
    const unsigned char value = static_cast<unsigned char>(gain);
    reinterpret_cast<volatile WaveCaptureState*>(device)->gain = value;
}
} // namespace nfs::audio
