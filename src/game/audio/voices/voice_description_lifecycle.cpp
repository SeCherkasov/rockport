#include "game/audio/registry/audio_group_registry.h"
#include "game/audio/voices/voice_description_detail.h"
namespace nfs::audio {
using namespace description_detail;
namespace {
// The size remains pending through the table/byte publications and the owner
// lookup; the block is pushed only after the allocator's size is reclaimed.
__attribute__((noipa,optimize("no-omit-frame-pointer")))
void AllocateHeader(VoiceDescription* self) {
    register VoiceDescription* held asm("esi")=self;
    const unsigned table=OwnTable();
    asm volatile("push $0x18\n\tmov %[table],%%eax\n\tmov %%eax,(%%esi)\n\t"
      "movb $0,0x6c(%%esi)\n\tmovb $0,0x7c(%%esi)\n\tcall %P[allocate]\n\t"
      "mov %%eax,0xfc(%%esi)\n\tmov %%eax,0x24(%%esi)\n\tmov %[owner],%%ecx\n\t"
      "mov (%%ecx),%%edx\n\tadd $4,%%esp\n\tpush %%eax\n\tcall *0xc(%%edx)"
      : "+S"(held)
      : [table] "m"(table),[owner] "m"(NFS_OBJ(bss_009C29AC)),[allocate] "i"(&AudioGroupRegistry::Allocate)
      : "eax","ecx","edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
}
__attribute__((noipa,optimize("no-omit-frame-pointer")))
unsigned ReleaseHeader(VoiceDescription* self) {
    register VoiceDescription* held asm("esi")=self;
    const unsigned table=OwnTable();
    unsigned answer;
    asm volatile("mov 0xfc(%%esi),%%eax\n\tpush %%eax\n\tmov %[table],%%eax\n\t"
      "mov %%eax,(%%esi)\n\tcall %P[release]\n\tadd $4,%%esp\n\tmov %%esi,%%ecx\n\t"
      "movl $%c[base],(%%ecx)"
      : "+S"(held),"=a"(answer) : [table] "m"(table),[release] "i"(&AudioGroupRegistry::Free),[base] "i"(NFS_AT(rdata_008C60B0))
      : "ecx","edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
    return answer;
}
}
VoiceDescription* VoiceDescription::Construct() {
    InitializeBase(this);
    AllocateHeader(this);
    auto& state=*static_cast<volatile VoiceDescription*>(this);
    state.savedLevel=At<volatile unsigned short>(state.header,0xc);
    state.handle=-1;
    return this;
}
unsigned VoiceDescription::Destroy() {
    return ReleaseHeader(this);
}
VoiceDescription* VoiceDescription::Delete(volatile unsigned* words) {
    Destroy();
    if((static_cast<unsigned char>(words[0])&1)!=0) memory::runtime::Release(this);
    return this;
}
unsigned VoiceDescription::HeaderLevel() const {
    return At<volatile unsigned short>(static_cast<const volatile VoiceDescription*>(this)->header,0xc);
}
unsigned VoiceDescription::HeaderPosition() const {
    return At<volatile unsigned short>(static_cast<const volatile VoiceDescription*>(this)->header,0xe);
}
}
