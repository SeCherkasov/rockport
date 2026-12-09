#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/audio/device/audio_library_mutex.h"
#include "game/audio/streams/streaming_voice_detail.h"
namespace nfs::audio {
using namespace stream_detail;
namespace {
__attribute__((noipa,optimize("no-omit-frame-pointer")))
int PublishLevel(StreamingVoice* self,volatile unsigned* words) {
    register StreamingVoice* held asm("esi")=self;
    int answer;
    asm volatile("mov %[words],%%eax\n\tfildl (%%eax)\n\tpush %%ecx\n\t"
      "mov 4(%%esi),%%ecx\n\tfmuls %[factor]\n\t"
      "fstps (%%esp)\n\tpush $-1\n\tpush %%ecx\n\tcall %P[set]\n\tadd $12,%%esp"
      : "=a"(answer), "+S"(held) : [words] "m"(words),
        [factor] "m"(::nfs::copy::raw::earlySharedFloatOneOver127), [set] "i"(&SetChannelFigure_81d5f2)
      : "ecx","edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
    return answer;
}
}
int StreamingVoice::SetLevel(volatile unsigned* words) {
    const int held=static_cast<int>(words[0]);
    if(held<0 || held>127) return 0;
    const int current=ReadVirtual(this,0x2c);
    if(current==held || current<0) return 0;
    ::nfs::audio::AudioLibraryMutex::Enter();
    const int answer=PublishLevel(this,words);
    ::nfs::audio::AudioLibraryMutex::Leave();
    void* destination=header;
    level=held; Field<unsigned char>(destination,0)=static_cast<unsigned char>(held);
    return answer;
}
int StreamingVoice::SetGroupLevel(volatile unsigned* words) {
    const int held=static_cast<int>(words[0]);
    if(held<0 || held>0x4000) return 0;
    const int current=ReadVirtual(this,0x44);
    if(current==held || current<0) return 0;
    ::nfs::audio::AudioLibraryMutex::Enter();
    const int answer=SetGroupLevel_81d0a3(handle,held);
    ::nfs::audio::AudioLibraryMutex::Leave();
    void* destination=header;
    Field<unsigned short>(destination,0xc)=static_cast<unsigned short>(held);
    groupLevel=static_cast<unsigned>(held); return answer;
}
int StreamingVoice::SetRate(volatile unsigned* words) {
    const int held=static_cast<int>(words[0]);
    if(held<0x800 || held>0x2000) return 0;
    const int current=ReadVirtual(this,0x4c);
    if(current==held || current<0) return 0;
    ::nfs::audio::AudioLibraryMutex::Enter();
    const int answer=SetWord_fa_81d0e6(handle,held);
    ::nfs::audio::AudioLibraryMutex::Leave();
    Field<unsigned short>(header,0xe)=static_cast<unsigned short>(held);
    return answer;
}
int StreamingVoice::Seek(volatile unsigned* words) {
    ::nfs::audio::AudioLibraryMutex::Enter();
    const unsigned held=words[0];
    const int answer=SetByte_f0_81d06c(handle,static_cast<int>(held));
    ::nfs::audio::AudioLibraryMutex::Leave(); position=held; return answer;
}
int StreamingVoice::Configure(volatile unsigned* words) {
    ::nfs::audio::AudioLibraryMutex::Enter();
    const unsigned second=words[1]; const unsigned first=words[0];
    const int answer=SetChannelValue_81cfcc(handle,static_cast<int>(first),static_cast<int>(second));
    ::nfs::audio::AudioLibraryMutex::Leave(); configuration=second; return answer;
}
}
