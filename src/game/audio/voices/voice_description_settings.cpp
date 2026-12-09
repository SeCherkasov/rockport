#include "game/audio/voices/voice_description_detail.h"
namespace nfs::audio {
using namespace description_detail;
namespace {
int CheckRequest(VoiceDescription* self,int requested,int minimum,int maximum,unsigned getter) {
    if(requested<minimum || requested>maximum) return -8;
    // Native holds the request across the getter; it is not a late stack read.
    asm volatile("" : "+r"(requested) : : "memory");
    using CurrentFn=int NFS_THISCALL(void*);
    const int current=Slot<CurrentFn>(self,getter)(self);
    return current==requested || current<0?-1:0;
}
// Keep the held table and passed level. The target load is after PUSH1.
__attribute__((noipa,optimize("no-omit-frame-pointer")))
void PublishLevel(VoiceDescription* self,int passed) {
    register VoiceDescription* held asm("esi")=self;
    const int value=passed;
    asm volatile("mov (%%esi),%%eax\n\tpush %[value]\n\tmov 0x48(%%eax),%%eax\n\t"
      "mov %%esi,%%ecx\n\tcall *%%eax"
      : "+S"(held) : [value] "m"(value)
      : "eax","ecx","edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
}
}
int VoiceDescription::CheckChannel(int requested) { return CheckRequest(this,requested,0,0x7f,0x2c); }
int VoiceDescription::CheckGroupLevel(int requested) { return CheckRequest(this,requested,0,0x4000,0x44); }
int VoiceDescription::CheckRate(int requested) { return CheckRequest(this,requested,0x800,0x2000,0x4c); }
unsigned VoiceDescription::SetSettings(const volatile unsigned* source) {
    unsigned value=0;
    auto* destination=reinterpret_cast<volatile unsigned*>(reinterpret_cast<unsigned char*>(this)+0x6c);
    for(unsigned i=0;i<4;++i) { value=source[i]; destination[i]=value; }
    return value;
}
int VoiceDescription::ResetLevel(volatile unsigned* words) {
    auto& state=*static_cast<volatile VoiceDescription*>(this);
    const int old=state.savedLevel;
    int level=0,passed=0;
    if(old>0) level=old;
    else {
        const unsigned fallback=At<volatile unsigned short>(state.header,0xc);
        if(fallback!=0) level=static_cast<int>(fallback);
    }
    if(words[0]==0) { level=old; passed=old; }
    PublishLevel(this,passed);
    state.savedLevel=level;
    return 0;
}
}
