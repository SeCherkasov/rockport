#include "game/audio/device/audio_library_mutex.h"
#include "game/audio/streams/streaming_voice_detail.h"
namespace nfs::audio {
using namespace stream_detail;
int StreamingVoice::Claim(volatile unsigned* words) {
    if(handle>=0) return -0xbc;
    const unsigned next=words[0]; const unsigned block=words[1];
    handle=static_cast<int>(next); changed=1; payload=block; return 0;
}
int StreamingVoice::ReleasePayload(volatile unsigned* words) {
    const int held=handle;
    if(held<0) return -0x2b;
    const unsigned block=payload;
    auto* output=reinterpret_cast<volatile unsigned*>(words[0]);
    handle=-1; *output=block; payload=0; return held;
}
unsigned StreamingVoice::SetWindow(volatile unsigned* words) {
    const unsigned base=words[0]; const unsigned length=words[1];
    windowBase=base; windowLength=length; return base;
}
int StreamingVoice::RecordStatus(volatile unsigned* words) {
    const int index=static_cast<int>(words[0]);
    if(index<0) return static_cast<int>(counters[7]);
    if(index>=recordCount) return -8;
    StreamingRecord* entry=records+index;
    if(entry->handle<0) return -8;
    return static_cast<int>(entry->settled);
}
unsigned StreamingVoice::Submit(volatile unsigned* words) {
    const unsigned request=words[0]; StreamingRecord* entry=records;
    const unsigned target=static_cast<unsigned>(entry->handle);
    return static_cast<unsigned>(SetSigned20_81cd74(static_cast<int>(target),static_cast<int>(request)));
}
bool StreamingVoice::ShiftQueue() {
    const int count=recordCount; lastQueued=count;
    int index=static_cast<int>(static_cast<unsigned>(count)-1u);
    const bool shifted=index>0;
    if(index>0) {
        StreamingRecord* held=records;
        do {
            auto* destination=reinterpret_cast<volatile unsigned*>(held+index);
            auto* source=reinterpret_cast<volatile unsigned*>(held+index-1);
            CopyWords(destination,source,5);
            held=records;
            if(held[index].handle<0) lastQueued=index-1;
        } while(--index>0);
    }
    return shifted;
}
namespace {
// The short and long transfers load handle cells on opposite sides of their
// first outgoing PUSH. The remaining four-word cdecl packet is common.
__attribute__((noipa,optimize("no-omit-frame-pointer")))
int QueueTransfer(StreamingVoice* self,volatile unsigned* words) {
    register StreamingVoice* held asm("esi")=self; unsigned answer;
    asm volatile(
        "mov 0x10c(%%esi),%%edx\n\tmov %[words],%%eax\n\tmov 4(%%eax),%%ecx\n\ttest %%edx,%%edx\n\tjz 1f\n\t"
        "mov 0x110(%%esi),%%edi\n\tmov %%ecx,%%eax\n\tshl $7,%%eax\n\tcmp %%edi,%%eax\n\tjge 1f\n\t"
        "mov 4(%%esi),%%ecx\n\tpush %%eax\n\tmov %[words],%%eax\n\tmov 12(%%eax),%%eax\n\t"
        "push %%edx\n\tpush %%eax\n\tpush %%ecx\n\tcall %P[shortTransfer]\n\tjmp 2f\n\t"
        "1: mov %[words],%%eax\n\tmov 12(%%eax),%%eax\n\tshl $7,%%ecx\n\tpush %%ecx\n\t"
        "mov 4(%%esi),%%ecx\n\tlea 0x7c(%%esi),%%edx\n\tpush %%edx\n\tpush %%eax\n\tpush %%ecx\n\tcall %P[longTransfer]\n\t"
        "2: add $16,%%esp"
      : "=a"(answer),"+S"(held)
      : [words] "m"(words),[shortTransfer] "i"(&StartAt_81cd54),[longTransfer] "i"(&Start_81c4b0)
      : "ecx","edx","edi","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
    return static_cast<int>(answer);
}
}
int StreamingVoice::Queue(volatile unsigned* words) {
    int answer=QueueTransfer(this,words);
    words[3]=static_cast<unsigned>(answer);
    if(answer>=0) {
        if(ShiftQueue()) answer=static_cast<int>(words[3]);
        records->handle=answer;
        StreamingRecord* entry=records;
        const unsigned fallback=words[4]; entry->fallback=fallback;
        entry=records;
        const unsigned nextMark=words[0]; entry->mark=static_cast<int>(nextMark);
        records->position=0xffffffffu; complete=0;
    }
    changed=1; return answer;
}
void StreamingVoice::LoadBuffer(volatile unsigned* words) {
    auto* source=reinterpret_cast<const volatile unsigned*>(words[0]);
    CopyWords(buffer,source,32);
}
int StreamingVoice::ReleaseSlot() {
    ::nfs::audio::AudioLibraryMutex::Enter();
    const int answer=SoundVoiceSlot::Release(handle);
    ::nfs::audio::AudioLibraryMutex::Leave(); complete=1;
    using Notify=void NFS_THISCALL(void*);
    const unsigned held=table;
    reinterpret_cast<Notify*>(Load(*reinterpret_cast<volatile unsigned*>(held+8)))(this);
    return answer;
}
}
