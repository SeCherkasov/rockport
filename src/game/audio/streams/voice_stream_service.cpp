#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/audio/voices/audio_voice_lane_storage.h"
#include "game/audio/device/audio_settings_page_storage.h"
#include "game/audio/device/audio_callback_registry_storage.h"
#include "game/audio/device/audio_library_mutex.h"
#include "game/audio/device/sound_callback_registry.h"
#include "game/audio/streams/stream_callback_registry.h"
#include "game/audio/streams/voice_stream_service.h"
#include "game/audio/voices/sound_voice_slot.h"
#include "core/fill.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
int CountLiveHandles_81c3b6();
int StreamStalled_81c345(void*);
int Submit_81bae3(int, void*);
void SettleVoices_81bed4(void*);
void ZeroFill_822050(void*, int);
void Queue_81c675(void*, void*);
}
namespace nfs::camera { void* Zero3_4666a0(void*); }
namespace nfs::sweep11 { void* ListPushFront_821ba4(void*, void*); }

namespace nfs::audio {
namespace {
using Word = unsigned __attribute__((may_alias));
using Byte = unsigned char __attribute__((may_alias));
using Float = float __attribute__((may_alias));
volatile Word& W(unsigned address, unsigned offset = 0) {
    return *reinterpret_cast<volatile Word*>(address + offset);
}
volatile Byte& B(unsigned address, unsigned offset = 0) {
    return *reinterpret_cast<volatile Byte*>(address + offset);
}
volatile Float& F(unsigned address) {
    return *reinterpret_cast<volatile Float*>(address);
}
int Signed(unsigned value) { return __builtin_bit_cast(int, value); }
unsigned Address(const volatile void* value) { return reinterpret_cast<unsigned>(value); }
void* Pointer(unsigned value) { return reinterpret_cast<void*>(value); }
int Level(unsigned value) { return __builtin_bit_cast(signed char, static_cast<unsigned char>(value)); }
volatile Word& StreamSlot(unsigned slot) { return W(NFS_AT(bss_009C1B68) + (slot << 2)); }
volatile VoiceStreamHeader& Header(unsigned address) {
    return *reinterpret_cast<volatile VoiceStreamHeader*>(address);
}
volatile VoiceStreamBuffer& Buffer(unsigned address) {
    return *reinterpret_cast<volatile VoiceStreamBuffer*>(address);
}
using ReleaseMessage = int(void*, void*);

void PublishGain(unsigned destination, long double value) {
    // Keep the held extended value; each destination has its own F32 store.
    asm volatile("fsts %0" : "=m"(F(destination)) : "t"(value) : "memory");
}

void InitializeGains(unsigned stream, unsigned pattern, unsigned gains, long double unit) {
    volatile VoiceStreamHeader& state = Header(stream);
    state.generation = 0;
    state.unk_04 = -1;
    CopyWords(const_cast<signed char*>(state.pattern), Pointer(pattern), 6u);
    state.gains = reinterpret_cast<float*>(gains);
    unsigned channel = 0;
    while (Signed(channel) < Signed(W(NFS_ADDR(AudioVoiceLaneState().channelCount)))) {
        const int level = state.pattern[5];
        const unsigned output = Address(state.gains);
        PublishGain(output + (channel << 2), static_cast<long double>(level) * unit);
        ++channel;
    }
    const int level = Level(B(pattern));
    const long double weighted = unit * static_cast<long double>(level);
    for (unsigned index = 0; index != 6; ++index) {
        volatile VoiceStreamChannel& channel = state.channels[index];
        channel.index = static_cast<unsigned char>(index);
        PublishGain(Address(&channel.gain), weighted);
        channel.flags = 0;
        channel.levelBits = 0xc9742400u;
    }
}
}  // namespace

__attribute__((noipa)) int VoiceStreamService::OpenIncoming(volatile unsigned* input) {
    if (B(NFS_ADDR(::nfs::audio::AudioCallbackState().library.ready)) == 0) return -10;
    ::nfs::audio::AudioLibraryMutex::Enter();
    const unsigned slots = B(NFS_ADDR(AudioSettingsState().page.format.streamSlotLimit));
    unsigned slot = 0;
    while (slot < slots && StreamSlot(slot) != 0) ++slot;
    if (slot >= slots) {
        ::nfs::audio::AudioLibraryMutex::Leave();
        return -9;
    }
    const unsigned stream = input[3];
    volatile VoiceStreamHeader& state = Header(stream);
    const unsigned gains = stream + 0x214u;
    const unsigned headerBytes = (W(NFS_ADDR(AudioVoiceLaneState().channelCount)) << 2) + 0x214u;
    input[4] = input[4] - headerBytes;
    unsigned cursor = stream + headerBytes;
    ZeroFill_822050(Pointer(stream), 0x214);
    const unsigned voices = input[1];
    const unsigned extentIndex = input[2];
    const unsigned voiceBytes = voices * 0x28u;
    input[4] = input[4] - voiceBytes;
    const unsigned cells = cursor;
    cursor += voiceBytes;
    const unsigned extent = ::nfs::audio::StreamCallbackRegistry::StorageBytes(Signed(extentIndex));
    input[4] = input[4] - extent;
    const unsigned tail = cursor;
    cursor += extent;
    ::nfs::camera::Zero3_4666a0(const_cast<StreamVoiceList*>(&state.live));
    ::nfs::camera::Zero3_4666a0(const_cast<StreamVoiceList*>(&state.idle));
    if (Signed(voices) > 0) {
        unsigned cell = cells;
        unsigned left = voices;
        do {
            ::nfs::sweep11::ListPushFront_821ba4(const_cast<StreamVoiceList*>(&state.idle), Pointer(cell));
            cell += 0x28u;
        } while (--left != 0);
    }
    const unsigned registeredExtent = ::nfs::audio::StreamCallbackRegistry::StorageBytes(Signed(input[2]));
    // These canonical callback values also occur in imported tables.
    const int registered = ::nfs::audio::StreamCallbackRegistry::Register(
        CodeAddress<void*>(0x0081c199u), CodeAddress<void*>(0x0081c1b9u),
        Signed(stream), Pointer(tail), Signed(registeredExtent));
    state.registration = registered;
    if (state.registration < 0) {
        ::nfs::audio::AudioLibraryMutex::Leave();
        return state.registration;
    }
    unsigned payload;
    if (input[6] != 0) {
        payload = input[5];
        state.externalPayload = 1;
    } else {
        const unsigned room = input[4];
        payload = Address(CodeAt<void*(int,int,int,void*,int)>(0x00862b38u)(
            Signed(voices + 2u), 1, 1, Pointer(cursor), Signed(room)));
        if (payload == 0) {
            ::nfs::audio::StreamCallbackRegistry::Drop(state.registration);
            ::nfs::audio::AudioLibraryMutex::Leave();
            return -9;
        }
        state.externalPayload = 0;
    }
    const unsigned pattern = input[0];
    const long double unit = F(NFS_AT(earlySharedFloatOneOver127));
    state.payload = Pointer(payload);
    InitializeGains(stream, pattern, gains, unit);
    state.ready = 1;
    if (CountLiveHandles_81c3b6() == 0) {
        SoundCallbackRegistry::Append(CodeAddress<SoundCallbackRegistry::Callback*>(0x0081c7b4u));
        W(NFS_AT(bss_009C21EC)) = CodeAddress(0x0081c90du);
    }
    const unsigned external = input[6];
    StreamSlot(slot) = stream;
    if (external == 0) {
        const int span = CodeAt<int(void*)>(0x00862bb6u)(state.payload);
        Submit_81bae3(Signed(slot), Pointer(__builtin_bit_cast(unsigned, span / 3)));
    }
    state.restart.headerPending = 0;
    SoundVoiceSlot::Release(Signed(slot));
    ::nfs::audio::AudioLibraryMutex::Leave();
    return Signed(slot);
}

int VoiceStreamService::ReleaseBlock(void* block) {
    const unsigned header = W(Address(block) - 4u);
    const unsigned slot = W(header) & 0xffu;
    const unsigned stream = StreamSlot(slot);
    void* const payload = Header(stream).payload;
    return CodeAt<ReleaseMessage>(0x00862b92u)(payload, Pointer(header));
}

void* VoiceStreamService::Consume(void*, unsigned count, void* owner) {
    const volatile unsigned initialCount = count;
    const volatile unsigned initialOwner = Address(owner);
    const unsigned stream = initialOwner;
    unsigned remaining = initialCount;
    volatile VoiceStreamHeader& state = Header(stream);
    unsigned cell = Address(state.live.first);
    unsigned round = 1;
    for (;;) {
        volatile VoiceStreamBuffer& buffer = Buffer(cell);
        unsigned excess = 0;
        if (remaining > buffer.remaining) {
            const unsigned room = buffer.remaining;
            excess = remaining - room;
            remaining -= excess;
        }
        buffer.position = buffer.position + remaining;
        buffer.remaining = buffer.remaining - remaining;
        const unsigned end = buffer.end;
        const unsigned position = buffer.position;
        void* answer = Pointer(cell);
        if (position >= end) answer = StreamVoicePool::Recycle(Signed(buffer.name));
        if (excess == 0) return answer;
        cell = Address(state.live.first);
        remaining = excess;
        if (++round > 200) return StreamVoicePool::Recycle(Signed(Buffer(cell).name));
    }
}

int VoiceStreamService::Dispatch(int slot, void* message) {
    const unsigned magic = W(Address(message));
    const unsigned stream = StreamSlot(__builtin_bit_cast(unsigned, slot));
    if (magic == 0x6c444353u) {
        Queue_81c675(Pointer(stream), message);
        return 1;
    }
    if (magic == 0x6c484353u) {
        CodeAt<void(int,void*)>(0x0081c218u)(slot, message);
        return 0;
    }
    CodeAt<ReleaseMessage>(0x00862b92u)(Header(stream).payload, message);
    return 1;
}

int VoiceStreamService::Pump() {
    ::nfs::audio::AudioLibraryMutex::Enter();
    unsigned slot = 0;
    while (Signed(slot) < static_cast<int>(B(NFS_ADDR(AudioSettingsState().page.format.streamSlotLimit)))) {
        const unsigned stream = StreamSlot(slot);
        if (stream != 0 && Header(stream).live.count != 0) {
            volatile VoiceStreamHeader& state = Header(stream);
            bool waiting = false;
            if (state.state == 2) {
                if (::nfs::audio::StreamCallbackRegistry::Total(state.registration) > 0) {
                    waiting = true;
                } else {
                    const unsigned restart = state.restartPosition;
                    const int registration = state.registration;
                    CopyWords(const_cast<unsigned*>(state.activeHeader),
                              const_cast<unsigned*>(state.restartHeader), 0x1au);
                    state.restart.headerPending = 0;
                    state.position = restart;
                    ::nfs::audio::StreamCallbackRegistry::Reset(registration);
                    SettleVoices_81bed4(Pointer(stream));
                }
            }
            if (!waiting && StreamStalled_81c345(Pointer(stream)) == 0) {
                int left = 8;
                if (state.state == 1) left = ::nfs::audio::StreamCallbackRegistry::Headroom(state.registration);
                if (left > 0) {
                    int dispatched = 0;
                    do {
                        void* const payload = state.payload;
                        --left;
                        void* const message = CodeAt<void*(void*)>(0x00862b89u)(payload);
                        if (message != nullptr) dispatched = Dispatch(Signed(slot), message);
                    } while (dispatched != 0 && left > 0);
                }
            }
        }
        ++slot;
    }
    return ::nfs::audio::AudioLibraryMutex::Leave();
}

int VoiceStreamService::CloseAll() {
    unsigned slot = 0;
    while (Signed(slot) < static_cast<int>(B(NFS_ADDR(AudioSettingsState().page.format.streamSlotLimit)))) {
        StreamVoicePool::Close(Signed(slot));
        ++slot;
    }
    return 0;
}
}  // namespace nfs::audio
