#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/audio/device/audio_library_mutex.h"
#include "game/audio/streams/stream_voice_status.h"
#include "game/audio/streams/sound_stream_buffer.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
int ApplyLaneValue_81cdc6(int handle, int lane, float value);
int SpreadOverChannels_81bdb2(int handle, int time, int level);
int SetChannelValue_81cfcc(int handle, int channel, int value);
int SetGroupLevel_81d0a3(int handle, int value);

namespace {
__attribute__((always_inline)) inline float ScaleInteger(int value, const float* factor) {
    float rounded;
    // Preserve the integer conversion and the single native float spill.
    __asm__ volatile("fildl %1\n\tfmuls %2\n\tfstps %0"
                     : "=m"(rounded) : "m"(value), "m"(*factor) : "st", "memory");
    return rounded;
}

int PercentLevel(unsigned volume) {
    return __builtin_bit_cast(int, volume * 127u) / 100;
}
}  // namespace

bool SoundStreamBuffer::IsPlaying() const {
    int record[7];
    ::nfs::audio::AudioLibraryMutex::Enter();
    StreamVoiceStatus::Query(static_cast<const volatile SoundStreamBuffer*>(this)->handle, record);
    if (record[1] < 0) {
        ::nfs::audio::AudioLibraryMutex::Leave();
        return false;
    }
    CodeAt<int(int, int*)>(0x0081cb91u)(record[1], &record[3]);
    ::nfs::audio::AudioLibraryMutex::Leave();
    return record[3] != 3 || record[0] > 0;
}

int SoundStreamBuffer::SetAzimuth(int angle) {
    ::nfs::audio::AudioLibraryMutex::Enter();
    const int current = static_cast<volatile SoundStreamBuffer*>(this)->handle;
    const float value = ScaleInteger(angle, reinterpret_cast<const float*>(NFS_AT(rdata_00896AEC)));
    const int answer = ApplyLaneValue_81cdc6(current, -1, value);
    ::nfs::audio::AudioLibraryMutex::Leave();
    return answer;
}

int SoundStreamBuffer::RampVolume(int value, int milliseconds) {
    if (value < 0) {
        value = 0;
    } else if (value > 100) {
        value = 100;
    }
    if (milliseconds < 0) {
        return -5;
    }
    auto* const fields = static_cast<volatile SoundStreamBuffer*>(this);
    fields->volume = static_cast<unsigned>(value);
    ::nfs::audio::AudioLibraryMutex::Enter();
    const int level = PercentLevel(fields->volume);
    const int answer = SpreadOverChannels_81bdb2(fields->handle, milliseconds, level);
    ::nfs::audio::AudioLibraryMutex::Leave();
    return answer >= 0 ? 0 : -3;
}

int SoundStreamBuffer::SetVolume(int value, unsigned percentWord) {
    auto* const fields = static_cast<volatile SoundStreamBuffer*>(this);
    if (static_cast<unsigned char>(percentWord) == 1) {
        if (value < 0) {
            value = 0;
        } else if (value > 100) {
            value = 100;
        }
        fields->volume = static_cast<unsigned>(value);
        ::nfs::audio::AudioLibraryMutex::Enter();
        const int level = PercentLevel(fields->volume);
        const int answer = SpreadOverChannels_81bdb2(fields->handle, 0xfa, level);
        ::nfs::audio::AudioLibraryMutex::Leave();
        return answer >= 0 ? 0 : -3;
    }
    fields->volume = static_cast<unsigned>(value);
    ::nfs::audio::AudioLibraryMutex::Enter();
    const int integer = __builtin_bit_cast(int, fields->volume);
    const int current = fields->handle;
    const float share = ScaleInteger(integer, reinterpret_cast<const float*>(NFS_AT(earlySharedFloatOneOver127)));
    const int answer = CodeAt<int(int, int, float)>(0x0081d5f2u)(current, -1, share);
    ::nfs::audio::AudioLibraryMutex::Leave();
    return answer;
}

unsigned SoundStreamBuffer::Volume() const {
    return static_cast<const volatile SoundStreamBuffer*>(this)->volume;
}

int SoundStreamBuffer::SetEffects(int first, int second) {
    ::nfs::audio::AudioLibraryMutex::Enter();
    const int answer = SetChannelValue_81cfcc(
        static_cast<volatile SoundStreamBuffer*>(this)->handle, first, second);
    ::nfs::audio::AudioLibraryMutex::Leave();
    return answer;
}

void* SoundStreamBuffer::sub_004B2390(void* argument) {
    ::nfs::audio::AudioLibraryMutex::Enter();
    void* const answer = CodeAt<void*(int, void*)>(0x0081d06cu)(
        static_cast<volatile SoundStreamBuffer*>(this)->handle, argument);
    ::nfs::audio::AudioLibraryMutex::Leave();
    return answer;
}

void* SoundStreamBuffer::sub_004B23C0(void* argument) {
    ::nfs::audio::AudioLibraryMutex::Enter();
    void* const answer = CodeAt<void*(int, void*)>(0x0081d0a3u)(
        static_cast<volatile SoundStreamBuffer*>(this)->handle, argument);
    ::nfs::audio::AudioLibraryMutex::Leave();
    return answer;
}

void* SoundStreamBuffer::sub_004B23F0(void* argument) {
    ::nfs::audio::AudioLibraryMutex::Enter();
    void* const answer = CodeAt<void*(int, void*)>(0x0081d0e6u)(
        static_cast<volatile SoundStreamBuffer*>(this)->handle, argument);
    ::nfs::audio::AudioLibraryMutex::Leave();
    return answer;
}

void* SoundStreamBuffer::sub_004B2420(void* argument) {
    ::nfs::audio::AudioLibraryMutex::Enter();
    void* const answer = CodeAt<void*(int, void*)>(0x0081d135u)(
        static_cast<volatile SoundStreamBuffer*>(this)->handle, argument);
    ::nfs::audio::AudioLibraryMutex::Leave();
    return answer;
}

void* SoundStreamBuffer::ReadStatus(void* output) const {
    ::nfs::audio::AudioLibraryMutex::Enter();
    void* const answer = reinterpret_cast<void*>(static_cast<unsigned>(
        StreamVoiceStatus::Query(
            static_cast<const volatile SoundStreamBuffer*>(this)->handle, output)));
    ::nfs::audio::AudioLibraryMutex::Leave();
    return answer;
}

int SoundStreamBuffer::RequestStatus(int handle, int requestWord) {
    ::nfs::audio::AudioLibraryMutex::Enter();
    const int answer = CodeAt<int(int, int)>(0x0081cb91u)(handle, requestWord);
    ::nfs::audio::AudioLibraryMutex::Leave();
    return answer;
}

int SoundStreamBuffer::Buffered() const {
    int status[3];
    ::nfs::audio::AudioLibraryMutex::Enter();
    const int answer = StreamVoiceStatus::Query(
        static_cast<const volatile SoundStreamBuffer*>(this)->handle, status);
    ::nfs::audio::AudioLibraryMutex::Leave();
    return answer < 0 ? 0 : status[2];
}

int SoundStreamBuffer::SetFlags0() {
    ::nfs::audio::AudioLibraryMutex::Enter();
    SetGroupLevel_81d0a3(static_cast<volatile SoundStreamBuffer*>(this)->handle, 0);
    return ::nfs::audio::AudioLibraryMutex::Leave();
}

int SoundStreamBuffer::SetFlags1000() {
    ::nfs::audio::AudioLibraryMutex::Enter();
    SetGroupLevel_81d0a3(static_cast<volatile SoundStreamBuffer*>(this)->handle, 0x1000);
    return ::nfs::audio::AudioLibraryMutex::Leave();
}

unsigned SoundStreamBuffer::ReadState() const {
    unsigned status[3];
    ::nfs::audio::AudioLibraryMutex::Enter();
    StreamVoiceStatus::Query(static_cast<const volatile SoundStreamBuffer*>(this)->handle, status);
    ::nfs::audio::AudioLibraryMutex::Leave();
    return status[0];
}

int SoundStreamBuffer::Position() const {
    int record[7];
    ::nfs::audio::AudioLibraryMutex::Enter();
    StreamVoiceStatus::Query(static_cast<const volatile SoundStreamBuffer*>(this)->handle, record);
    ::nfs::audio::AudioLibraryMutex::Leave();
    const int voice = record[1];
    ::nfs::audio::AudioLibraryMutex::Enter();
    CodeAt<int(int, int*)>(0x0081cb91u)(voice, &record[3]);
    ::nfs::audio::AudioLibraryMutex::Leave();
    return record[4];
}

int SoundStreamBuffer::TimeRemaining() const {
    int record[7];
    ::nfs::audio::AudioLibraryMutex::Enter();
    StreamVoiceStatus::Query(static_cast<const volatile SoundStreamBuffer*>(this)->handle, record);
    ::nfs::audio::AudioLibraryMutex::Leave();
    const int voice = record[1];
    ::nfs::audio::AudioLibraryMutex::Enter();
    CodeAt<int(int, int*)>(0x0081cb91u)(voice, &record[3]);
    ::nfs::audio::AudioLibraryMutex::Leave();
    return record[5];
}

}  // namespace nfs::audio
