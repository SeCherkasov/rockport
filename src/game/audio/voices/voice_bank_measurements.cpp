#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/audio/device/audio_library_mutex.h"
#include "game/audio/registry/audio_group_registry.h"
#include "game/math/scalar/integer_conversion_x87.h"
#include "game/audio/voices/voice_bank_detail.h"
namespace nfs::audio {
using namespace bank_detail;
namespace {
// Exact aliases of the three output regions passed to ReadHeader_862fbb.
struct QueryFrame {
    unsigned char spare[0x68];
    volatile int total;
    unsigned unk_6c[6];
    volatile int frames;
    volatile unsigned extra;
    volatile int denominator;
    volatile int status;
};
static_assert(offsetof(QueryFrame,frames)==0x84);
static_assert(sizeof(QueryFrame)==0x94);
__attribute__((noipa,optimize("no-omit-frame-pointer")))
int QueryPlayback(VoiceBank* self,int stream,QueryFrame* frame) {
    register VoiceBank* held asm("esi")=self; int status;
    asm volatile("mov %[frame],%%eax\n\tlea 0x68(%%eax),%%ecx\n\tpush %%ecx\n\tpush %%eax\n\tmov 4(%%esi),%%edx\n\tlea 0x84(%%eax),%%ecx\n\tpush %%ecx\n\tpush %[stream]\n\tpush %%edx\n\tcall %P[query]\n\tadd $20,%%esp"
      : "=a"(status),"+S"(held) : [frame] "m"(frame),[stream] "m"(stream),[query] "i"(&ReadHeader_862fbb)
      : "ecx","edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
    return status;
}
struct Measurement { unsigned rate,span; };
__attribute__((noipa,optimize("no-omit-frame-pointer")))
Measurement Measure(QueryFrame* frame,int count) {
    register QueryFrame* held asm("esi")=frame; unsigned rate,span;
    const void* bias=&::nfs::copy::raw::sharedUnsigned32WrapFloat; const void* thousand=&::nfs::copy::raw::sharedMillisecondsPerSecond;
    asm volatile("mov %[count],%%eax\n\tmov 0x68(%%esi),%%ecx\n\tfildl 0x68(%%esi)\n\tlea (%%eax,%%eax,4),%%edi\n\tshl $1,%%edi\n\ttest %%ecx,%%ecx\n\tjns 1f\n\tmov %[bias],%%eax\n\tfadds (%%eax)\n\t"
      "1: movzwl 0x84(%%esi),%%edx\n\tmov %%edx,0x8c(%%esi)\n\tfidivl 0x8c(%%esi)\n\tmov %[thousand],%%eax\n\tfmuls (%%eax)\n\tcall %P[convert]"
      : "=a"(rate),"=D"(span),"+S"(held) : [count] "m"(count),[bias] "m"(bias),[thousand] "m"(thousand),[convert] "i"(&::nfs::math::TruncateX87ToInt64)
      : "ecx","edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
    return {rate,span};
}
}
int VoiceBank::RebuildCounters() {
    auto* destination=reinterpret_cast<unsigned*>(const_cast<int*>(&mark)); unsigned count=14;
    asm volatile("rep stosl" : "+D"(destination),"+c"(count) : "a"(0u) : "cc","memory");
    const int initial=handle;
    counters[2]=0xffffffffu; counters[1]=0xffffffffu; mark=-1; counters[11]=0xffffffffu;
    QueryFrame frame; frame.status=-8; frame.extra=0;
    counters[3]=1;
    if(initial<0) return 1;
    changed=1; ::nfs::audio::AudioLibraryMutex::Enter();
    unsigned measuredRate=0,measuredSpan=0;
    const int stream=currentEntry;
    if(stream>=0 && activeVoice>=0) {
        frame.status=QueryPlayback(this,stream,&frame);
        if(frame.status<0) { selected=-1; handle=-1; activeVoice=-1; }
        else {
            const int count=Remaining_862f00(activeVoice);
            if(count<0) {
                handle=-1; activeVoice=-1;
                status=frame.status; changed=0; return ::nfs::audio::AudioLibraryMutex::Leave();
            }
            const Measurement measure=Measure(&frame,count);
            measuredRate=measure.rate; measuredSpan=measure.span;
            const int key=selected;
            void* record=nullptr;
            if(key>=0) record=AudioGroupRegistry::FindRecord(key);
            asm volatile("" : "+r"(record) : : "memory");
            if((Field<unsigned char>(record,0xc)&2)!=0) {
                const unsigned lanes=(Field<unsigned>(record,4)>>20)&15;
                const unsigned heldRemaining=static_cast<unsigned>(remaining);
                frame.extra=lanes-heldRemaining-1u;
                counters[4]=lanes*measuredRate;
            } else counters[4]=measuredRate;
            const int opened=Level_862eb8(activeVoice);
            if(opened<0) level=opened;
        }
        const int heldSelected=selected,heldRemaining=remaining;
        const unsigned extra=frame.extra;
        const unsigned combined=measuredRate*extra+measuredSpan;
        mark=heldSelected; counters[1]=static_cast<unsigned>(heldSelected);
        const int heldVoice=activeVoice;
        rate=measuredRate; span=static_cast<int>(measuredSpan); counters[11]=measuredSpan;
        counters[7]=combined; counters[0]=static_cast<unsigned>(heldRemaining);
        counters[10]=measuredRate; counters[2]=static_cast<unsigned>(heldVoice);
    }
    status=frame.status; changed=0; return ::nfs::audio::AudioLibraryMutex::Leave();
}
}
