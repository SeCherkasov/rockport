#include "game/audio/registry/audio_group_registry.h"
#include "game/audio/voices/voice_bank_detail.h"
#include "game/audio/voices/voice_description.h"
namespace nfs::audio {
using namespace bank_detail;
namespace {
// The allocation size is already pending when the derived state is published;
// it remains pending through the initial REP clear of the allocated entries.
__attribute__((noipa,optimize("no-omit-frame-pointer")))
void AllocateEntries(VoiceBank* self,unsigned bytes) {
    register VoiceBank* held asm("esi")=self;
    register unsigned size asm("ebx")=bytes;
    const unsigned table=OwnTable();
    asm volatile("push %%ebx\n\tmov %[table],%%eax\n\tmov %%eax,(%%esi)\n\t"
      "movl $-1,0x108(%%esi)\n\tmovl $0,0x10c(%%esi)\n\tmovl $0,0x118(%%esi)\n\t"
      "movl $0,0x110(%%esi)\n\tmovl $-1,0x114(%%esi)\n\tcall %P[allocate]\n\t"
      "mov %%eax,0x68(%%esi)\n\tmov %%eax,%%edi\n\tmov %%ebx,%%ecx\n\tshr $2,%%ecx\n\txor %%eax,%%eax\n\trep stosl\n\t"
      "mov %%ebx,%%ecx\n\tand $3,%%ecx\n\tadd $4,%%esp\n\trep stosb"
      : "+S"(held),"+b"(size) : [table] "m"(table),[allocate] "i"(&AudioGroupRegistry::Allocate)
      : "eax","ecx","edx","edi","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
}
__attribute__((noipa,optimize("no-omit-frame-pointer")))
void ReleaseHeader(VoiceBank* self) {
    register VoiceBank* held asm("esi")=self; const unsigned table=BaseTable();
    asm volatile("mov 0xfc(%%esi),%%eax\n\tpush %%eax\n\tmov %[table],%%eax\n\tmov %%eax,(%%esi)\n\tcall %P[release]\n\tadd $4,%%esp"
      : "+S"(held) : [table] "m"(table),[release] "i"(&AudioGroupRegistry::Free)
      : "eax","ecx","edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
}
}
VoiceBank* VoiceBank::Construct(volatile unsigned* words) {
    Construct_82a280(this);
    const int heldCount=static_cast<int>(words[0]);
    AllocateEntries(this,static_cast<unsigned>(heldCount)*0x28u);
    if(heldCount>0) for(int index=0;index<heldCount;++index) entries[index].key=-1;
    entryCount=heldCount; return this;
}
void VoiceBank::Destroy() {
    table=OwnTable();
    unsigned index=0;
    if(static_cast<int>(VoiceDescription::ChannelCount(this))>0) do {
        DropVoiceBankEntry_82acb0(this,index);
        ++index;
    } while(static_cast<int>(index)<static_cast<int>(VoiceDescription::ChannelCount(this)));
    void* held=entries;
    if(held!=nullptr) AudioGroupRegistry::Free(held);
    ReleaseHeader(this);
    VoiceDescription::RestoreBaseDispatch(table);
}
VoiceBank* VoiceBank::Delete(volatile unsigned* words) {
    Destroy();
    if((static_cast<unsigned char>(words[0])&1)!=0) AudioGroupRegistry::Free(this);
    return this;
}
int VoiceBank::Create(volatile unsigned* words) {
    auto* block=static_cast<VoiceBank*>(AudioGroupRegistry::Allocate(sizeof(VoiceBank)));
    VoiceBank* object=block?ConstructVoiceBank_82a5f0(block,words[1]):nullptr;
    *reinterpret_cast<VoiceBank* volatile*>(words[0])=object;
    return 0;
}
}
