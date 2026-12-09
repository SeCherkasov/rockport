#include "game/audio/banks/voice_bank_slots.h"
#include "game/audio/voices/voice_bank_detail.h"
namespace nfs::audio::bank_detail {
// Every keyed dispatch reads the virtual target only with its key pending.
__attribute__((noipa,optimize("no-omit-frame-pointer")))
VoiceBankEntry* FindDispatched(VoiceBank* self,unsigned key) {
    register VoiceBank* held asm("esi")=self; VoiceBankEntry* entry;
    asm volatile("mov (%%esi),%%eax\n\tpush %[key]\n\tmov %%esi,%%ecx\n\tcall *0x74(%%eax)"
      : "=a"(entry),"+S"(held) : [key] "m"(key)
      : "ecx","edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
    return entry;
}
}
namespace nfs::audio {
using namespace bank_detail;
namespace {
__attribute__((noipa,optimize("no-omit-frame-pointer")))
int TakeAndDrop(VoiceBank* self,VoiceBankEntry* entry,unsigned key) {
    register VoiceBank* held asm("esi")=self; int answer;
    asm volatile("mov (%%esi),%%edx\n\tmov %[entry],%%eax\n\tmov 0x1c(%%eax),%%edi\n\tpush %[key]\n\tmov %%esi,%%ecx\n\tcall *0x88(%%edx)\n\tmov %%edi,%%eax"
      : "=a"(answer),"+S"(held) : [entry] "m"(entry),[key] "m"(key)
      : "ecx","edx","edi","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
    return answer;
}
}
VoiceBankEntry* VoiceBank::Find(volatile unsigned* words) {
    int index=0;
    if(ReadCount(this)>0) do {
        VoiceBankEntry* held=entries+index;
        const unsigned wanted=words[0];
        if(static_cast<unsigned>(held->key)==wanted) return entries+index;
        ++index;
    } while(index<ReadCount(this));
    return nullptr;
}
VoiceBankEntry* VoiceBank::FindFree() {
    int index=0;
    if(ReadCount(this)>0) do {
        if(entries[index].key<0) return entries+index;
        ++index;
    } while(index<ReadCount(this));
    return nullptr;
}
int VoiceBank::HasEntry(volatile unsigned* words) { return FindDispatched(this,words[0])!=nullptr?1:0; }
int VoiceBank::Queue(volatile unsigned* words) {
    const unsigned heldKey=words[0];
    if(FindDispatched(this,heldKey)!=nullptr) return -0xbc;
    using Free = VoiceBankEntry* NFS_THISCALL(void*);
    const unsigned heldTable=table;
    auto* entry=reinterpret_cast<Free*>(Load(*reinterpret_cast<volatile unsigned*>(heldTable+0x78)))(this);
    if(entry==nullptr) return -13;
    const unsigned value=words[1];
    entry->key=static_cast<int>(heldKey); entry->active=1;
    entry->handle=static_cast<int>(value); entry->borrowed=1; entry->limit=100;
    return 0;
}
int VoiceBank::Take(volatile unsigned* words) {
    const unsigned heldKey=words[0];
    auto* entry=FindDispatched(this,heldKey);
    return entry?TakeAndDrop(this,entry,heldKey):-8;
}
int VoiceBank::Apply(volatile unsigned* words) {
    auto* entry=FindDispatched(this,words[0]);
    if(entry==nullptr) return -8;
    auto* source=reinterpret_cast<unsigned char*>(words[1]);
    return RegisterVoiceBankSlot(reinterpret_cast<unsigned*>(const_cast<int*>(&entry->handle)),source+0x100);
}
int VoiceBank::StreamStatus(volatile unsigned* words) { return words[0]==0?static_cast<int>(counters[11]):-1; }
}
