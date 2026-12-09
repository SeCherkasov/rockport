#include "game/audio/device/audio_library_mutex.h"
#include "game/audio/formats/audio_parameter_record.h"
#include "game/audio/voices/stream_voice_pool.h"
#include "game/audio/voices/sound_voice_slot.h"
#include "game/audio/streams/sound_stream_buffer.h"
#include "game/memory/allocation/heap.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/thread/cooperative_timers.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
int SpreadOverChannels_81bdb2(int handle, int time, int level);
int Start_81c4b0(int handle, int first, int second, int third);

namespace {
unsigned PoolFlags() {
    return *OpaqueAt<volatile unsigned>(NFS_AT(data_008EE558));
}
}  // namespace

int SoundStreamBuffer::Create(unsigned first, unsigned second, unsigned extraBytes) {
    unsigned char description[0x18];
    ::nfs::audio::AudioParameterRecord::Reset(description);
    description[0] = 0x64;
    description[5] = 0;
    const unsigned required = CodeAt<unsigned(unsigned, unsigned)>(0x0081d55bu)(second, first);
    auto* const fields = static_cast<volatile SoundStreamBuffer*>(this);
    fields->unk_04 = reinterpret_cast<unsigned>(fields->buffer) + required;
    const unsigned size = required + extraBytes;
    fields->bufferBytes = size;
    void* const allocation = AllocateStorage(size);
    fields->buffer = allocation;
    return Open(first, second, allocation, extraBytes,
                reinterpret_cast<unsigned>(description));
}

void* SoundStreamBuffer::AllocateStorage(unsigned size) {
    const unsigned largest = memory::HeapLargestFreeBlock(PoolFlags());
    unsigned flags;
    if (__builtin_bit_cast(int, size) <= __builtin_bit_cast(int, largest)) {
        flags = (PoolFlags() & 0xfu) + 0x1000u;
    } else {
        memory::HeapDumpPool(__builtin_bit_cast(int, PoolFlags()), 0, 0x7fffffff);
        flags = 0x1000u;
    }
    return memory::HeapAlloc(size, flags);
}

int SoundStreamBuffer::Open(unsigned first, unsigned second, void* storage,
                            unsigned sizeWord, unsigned descriptionWord) {
    auto* const fields = static_cast<volatile SoundStreamBuffer*>(this);
    fields->buffer = storage;
    const int opened = CodeAt<int(unsigned, unsigned, unsigned, void*, unsigned)>(
        0x0081cb57u)(descriptionWord, second, first, storage, sizeWord);
    fields->handle = opened;
    fields->bufferBytes = sizeWord;
    if (opened < 0) {
        void* const allocation = fields->buffer;
        if (allocation != nullptr) {
            memory::HeapFree(allocation);
        }
        return fields->handle;
    }
    fields->volume = 0;
    ::nfs::audio::AudioLibraryMutex::Enter();
    SpreadOverChannels_81bdb2(fields->handle, 0, 0);
    ::nfs::audio::AudioLibraryMutex::Leave();
    return fields->handle;
}

void SoundStreamBuffer::CloseStream() {
    auto* const fields = static_cast<volatile SoundStreamBuffer*>(this);
    const int current = fields->handle;
    if (current < 0) {
        return;
    }
    SoundVoiceSlot::Release(current);
    const unsigned until = CodeAt<unsigned()>(0x0045ce40u)() + 0x14u;
    while (until > CodeAt<unsigned()>(0x0045ce40u)()) {
        thread::CooperativeTimers::Service();
    }
    StreamVoicePool::Close(fields->handle);
}

void SoundStreamBuffer::Destroy() {
    auto* const fields = static_cast<volatile SoundStreamBuffer*>(this);
    if (fields->handle < 0) {
        return;
    }
    CloseStream();
    void* const allocation = fields->buffer;
    if (allocation != nullptr) {
        memory::HeapFree(allocation);
    }
}

int SoundStreamBuffer::Stop() {
    const int answer = SoundVoiceSlot::Release(static_cast<volatile SoundStreamBuffer*>(this)->handle);
    return answer >= 0 ? 0 : -3;
}

int SoundStreamBuffer::Submit(int first, int second, int third) {
    return Start_81c4b0(static_cast<volatile SoundStreamBuffer*>(this)->handle,
                       third, first, second);
}

int SoundStreamBuffer::Seek(int first, int second, int, int fourth) {
    const unsigned scaled = static_cast<unsigned>(fourth) << 7;
    return CodeAt<int(int, int, int, int)>(0x0081cd54u)(
        static_cast<volatile SoundStreamBuffer*>(this)->handle,
        first, second, __builtin_bit_cast(int, scaled));
}

int SoundStreamBuffer::Restart(int first, int second) {
    auto* const fields = static_cast<volatile SoundStreamBuffer*>(this);
    if (IsPlaying()) {
        SoundVoiceSlot::Release(fields->handle);
    }
    return Start_81c4b0(fields->handle, 0, first, second);
}

}  // namespace nfs::audio
