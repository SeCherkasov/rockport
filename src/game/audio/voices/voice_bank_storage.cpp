#include "game/audio/registry/audio_group_registry.h"
#include "game/audio/voices/voice_description_table.h"
#include "game/audio/voices/voice_bank_detail.h"
namespace nfs::audio {
using namespace bank_detail;
namespace {
__attribute__((noipa,optimize("no-omit-frame-pointer")))
int ReleaseEntry(VoiceBankEntry* entry,int handle) {
    register VoiceBankEntry* held asm("esi")=entry; int answer;
    asm volatile("push %[handle]\n\tcall %P[unload]\n\tmov %%eax,%%edi\n\tmov 0x20(%%esi),%%eax\n\tpush %%eax\n\tcall %P[release]\n\tadd $8,%%esp\n\tmov %%edi,%%eax"
      : "=a"(answer),"+S"(held) : [handle] "m"(handle),[unload] "i"(&UnloadSlot_81f86b),[release] "i"(&AudioGroupRegistry::Free)
      : "ecx","edx","edi","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
    return answer;
}
__attribute__((noipa,optimize("no-omit-frame-pointer")))
void* AllocateReplacement(int handle) {
    void* result;
    asm volatile("push %[handle]\n\tcall %P[size]\n\tpush %%eax\n\tcall %P[allocate]\n\tadd $8,%%esp"
      : "=a"(result) : [handle] "m"(handle),[size] "i"(&VoiceDescriptionTable::DataBytes),[allocate] "i"(&AudioGroupRegistry::Allocate)
      : "ecx","edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
    return result;
}
__attribute__((noipa,optimize("no-omit-frame-pointer")))
void ReplaceEntryBuffer(VoiceBankEntry* entry,void* replacement) {
    register VoiceBankEntry* held asm("esi")=entry;
    asm volatile("mov 0x1c(%%esi),%%eax\n\tpush %%eax\n\tpush %[replacement]\n\tcall %P[fill]\n\tmov 0x20(%%esi),%%ecx\n\tpush %%ecx\n\tcall %P[release]\n\tadd $12,%%esp"
      : "+S"(held) : [replacement] "m"(replacement),[fill] "i"(&sweep16::SwapVoiceBuffer_8221d3),[release] "i"(&AudioGroupRegistry::Free)
      : "eax","ecx","edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
}
}
int VoiceBank::Drop(volatile unsigned* words) {
    auto* entry=FindDispatched(this,words[0]);
    int answer=0;
    if(entry!=nullptr) {
        const int held=entry->handle;
        if(held!=-1) {
            if(entry->borrowed==0) answer=ReleaseEntry(entry,held);
            auto* destination=reinterpret_cast<volatile unsigned*>(entry);
            for(unsigned i=0;i!=10;++i) destination[i]=0;
            entry->handle=-1; entry->key=-1;
        }
    }
    return answer;
}
int VoiceBank::Rebuffer(volatile unsigned* words) {
    auto* entry=FindDispatched(this,words[0]);
    if(entry==nullptr) return -8;
    const int held=entry->handle;
    if(held==-1 || words[1]!=7) return -8;
    void* replacement=AllocateReplacement(held);
    if(replacement==nullptr) return -8;
    ReplaceEntryBuffer(entry,replacement);
    entry->buffer=replacement; return 0;
}
}
