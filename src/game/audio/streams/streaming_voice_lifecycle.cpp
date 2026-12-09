#include "game/audio/voices/voice_description.h"
#include "game/audio/registry/audio_group_registry.h"
#include "game/audio/voices/stream_voice_pool.h"
#include "game/audio/streams/streaming_voice_detail.h"
namespace nfs::audio {
using namespace stream_detail;
StreamingVoice* StreamingVoice::Construct(volatile unsigned* arguments) {
    Construct_82a280(this);
    const int requested=static_cast<int>(arguments[0]);
    table=OwnTable(); recordCount=requested;
    if(requested<1) recordCount=1;
    const unsigned bytes=static_cast<unsigned>(recordCount)*20u;
    auto* allocated=static_cast<StreamingRecord*>(AudioGroupRegistry::Allocate(bytes));
    records=allocated;
    if(allocated==nullptr) recordCount=0;
    int index=0;
    if(recordCount>0) do {
        records[index].settled=0;
        records[index].fallback=0;
        records[index].handle=-1;
        ++index;
    } while(index<recordCount);
    windowBase=0; windowLength=0; payload=0;
    return this;
}
namespace {
__attribute__((noipa,optimize("no-omit-frame-pointer")))
unsigned ClosePayload(StreamingVoice* self,int handle) {
    register StreamingVoice* held asm("esi")=self; unsigned block;
    asm volatile("push %[handle]\n\tcall %P[close]\n\tmov 0x104(%%esi),%%eax\n\tadd $4,%%esp"
      : "=a"(block),"+S"(held) : [handle] "m"(handle),[close] "i"(&StreamVoicePool::Close)
      : "ecx","edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
    return block;
}
// The first free argument remains on the stack through the second free;
// the base table becomes visible only after its header word is pending.
__attribute__((noipa,optimize("no-omit-frame-pointer")))
void ReleaseStorage(StreamingVoice* self) {
    register StreamingVoice* held asm("esi")=self;
    const unsigned base=BaseTable();
    asm volatile("mov 0x108(%%esi),%%eax\n\tpush %%eax\n\t"
        "call %P[release]\n\tmov 0xfc(%%esi),%%eax\n\tpush %%eax\n\t"
        "mov %[base],%%eax\n\tmov %%eax,(%%esi)\n\tcall %P[release]\n\tadd $8,%%esp"
        : "+S"(held) : [base] "m"(base), [release] "i"(&AudioGroupRegistry::Free)
        : "eax","ecx","edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
}
}
void StreamingVoice::Destroy() {
    int held=handle;
    asm volatile("" : "+r"(held) : : "memory");
    table=OwnTable();
    if(held>=0) {
        const unsigned block=ClosePayload(this,held);
        if(block!=0) AudioGroupRegistry::Free(reinterpret_cast<void*>(block));
    }
    ReleaseStorage(this);
    VoiceDescription::RestoreBaseDispatch(table);
}
StreamingVoice* StreamingVoice::Delete(volatile unsigned* arguments) {
    Destroy();
    if((static_cast<unsigned char>(arguments[0])&1)!=0) AudioGroupRegistry::Free(this);
    return this;
}
}
