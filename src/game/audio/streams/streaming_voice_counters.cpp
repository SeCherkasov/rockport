#include "game/audio/registry/audio_group_registry_slots.h"
#include "game/audio/device/audio_library_mutex.h"
#include "game/audio/streams/stream_voice_status.h"
#include "game/audio/streams/streaming_voice_detail.h"
namespace nfs::audio {
using namespace stream_detail;
namespace {
struct QueueCount { int capacity, reported; };
__attribute__((noipa,optimize("no-omit-frame-pointer")))
QueueCount QueryQueueCount(StreamingVoice* self,int* reply) {
    register StreamingVoice* held asm("esi")=self; int capacity,reported;
    asm volatile("mov 4(%%esi),%%ecx\n\tpush %[reply]\n\tpush %%ecx\n\tcall %P[query]\n\tmov 0x18(%%esi),%%eax\n\tmov %[reply],%%edx\n\tmov (%%edx),%%ecx\n\tadd $8,%%esp"
      : "=a"(capacity),"=c"(reported),"+S"(held)
      : [reply] "m"(reply),[query] "i"(&StreamVoiceStatus::Query)
      : "edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
    return {capacity,reported};
}
__attribute__((noipa,optimize("no-omit-frame-pointer")))
int QueryQueuedRecord(int target,int* reply) {
    int tag;
    asm volatile("push %[reply]\n\tpush %[target]\n\tcall %P[query]\n\tmov %[reply],%%edx\n\tmov (%%edx),%%eax\n\tadd $8,%%esp"
      : "=a"(tag) : [reply] "m"(reply),[target] "m"(target),[query] "i"(&VoiceState_81cb91)
      : "ecx","edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
    return tag;
}
// Keep the pending handle through publication, and through level/changed/
// reserve reads following the callback, exactly as 82B222..237.
__attribute__((noipa,optimize("no-omit-frame-pointer")))
int PublishFirst(StreamingVoice* self) {
    register StreamingVoice* held asm("esi")=self;
    auto* reserve=reinterpret_cast<volatile int*>(NFS_AT(bss_009C2978));
    int value;
    asm volatile("mov 0x108(%%esi),%%eax\n\tmov 12(%%eax),%%ecx\n\tmov %%ecx,0x34(%%esi)\n\t"
      "mov 4(%%eax),%%edx\n\tmov 4(%%esi),%%ecx\n\tmov %%edx,0x38(%%esi)\n\t"
      "mov (%%eax),%%eax\n\tpush %%ecx\n\tmov %%eax,0x40(%%esi)\n\tcall %P[level]\n\t"
      "mov %%eax,0x14(%%esi)\n\tmovl $0,0x20(%%esi)\n\tmov %[reserve],%%eax\n\tmov (%%eax),%%eax\n\tadd $4,%%esp"
      : "=a"(value), "+S"(held) : [reserve] "m"(reserve), [level] "i"(&LevelOrStored_863077)
      : "ecx","edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
    return value;
}
}
void StreamingVoice::AccumulateRecord(int index,const int* reply,int tag) {
    const volatile int* query=reply;
    if(tag==1) {
        StreamingRecord* entry=records+index;
        const unsigned fallback=entry->fallback; entry->settled=fallback;
        const unsigned total=counters[7];
        const unsigned next=records[index].fallback;
        const unsigned completed=counters[6];
        counters[7]=total+next;
        const unsigned addition=static_cast<unsigned>(query[3]);
        counters[6]=completed+addition; complete=0;
    } else if(tag==0 || tag==2) {
        const unsigned reported=static_cast<unsigned>(query[2]);
        records[index].settled=reported;
        if(query[1]==0 && query[2]==0) {
            StreamingRecord* entry=records+index;
            const unsigned fallback=entry->fallback; entry->settled=fallback;
        }
        const unsigned settled=records[index].settled;
        const unsigned total=counters[7]; const unsigned completed=counters[6];
        counters[3]=settled;
        const int addition=query[3]; counters[7]=total+settled;
        const int requested=query[2];
        counters[6]=completed+static_cast<unsigned>(addition);
        if(addition<requested) complete=0;
    } else {
        records[index].handle=-1; records[index].mark=-1;
    }
    StreamingRecord* entry=records+index;
    const int selected=entry->mark;
    if(selected>=0) { mark=selected; markPosition=entry->position; }
}
int StreamingVoice::RebuildCounters() {
    auto* destination=reinterpret_cast<unsigned*>(const_cast<int*>(&mark));
    unsigned count=14;
    asm volatile("rep stosl" : "+D"(destination), "+c"(count) : "a"(0u) : "cc","memory");
    firstHandle=-1; firstMark=-1; mark=-1;
    const int initial=handle;
    if(initial<0) return initial;
    changed=1; complete=1;
    ::nfs::audio::AudioLibraryMutex::Enter();
    int countReply[3];
    const QueueCount query=QueryQueueCount(this,countReply);
    const int heldCount=query.capacity;
    const int asked=query.reported;
    counters[7]=0; counters[6]=0;
    if(asked>=heldCount) complete=0;
    int index=0;
    if(heldCount>0) do {
        records[index].settled=0;
        const int target=records[index].handle;
        if(target>=0) {
            int reply[4];
            const int tag=QueryQueuedRecord(target,reply);
            AccumulateRecord(index,reply,tag);
        }
        const int freshCount=recordCount;
        ++index;
        if(index>=freshCount) break;
    } while(true);
    const int reserve=PublishFirst(this);
    if(reserve>0 && static_cast<int>(counters[7])>0) {
        void* slots=Field<void*>(reinterpret_cast<void*>(::nfs::audio::ActiveBankAddress()),0);
        const unsigned unit=Field<unsigned>(slots,0x10);
        const unsigned total=counters[7];
        const unsigned slice=unit*static_cast<unsigned>(reserve);
        const unsigned completed=counters[6];
        const unsigned left=total-slice; counters[7]=left;
        const unsigned last=counters[3];
        const unsigned completedLeft=completed-slice;
        counters[6]=completedLeft; counters[3]=last-slice;
        if(static_cast<int>(left)<0) counters[7]=0;
        if(static_cast<int>(completedLeft)<0) counters[6]=0;
        if(static_cast<int>(counters[3])<0) counters[3]=0;
    }
    return ::nfs::audio::AudioLibraryMutex::Leave();
}
}
