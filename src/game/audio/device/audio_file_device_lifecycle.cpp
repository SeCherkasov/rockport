#include "game/audio/registry/audio_group_registry.h"
#include "game/audio/device/audio_file_device_detail.h"
#include "core/hook.h"

#include <cstddef>

namespace nfs::audio {
using namespace file_device_detail;
namespace {
__attribute__((noipa,optimize("no-omit-frame-pointer")))
void RegisterService(AudioFileDevice* self,unsigned tableBeforeCleanup) {
    register AudioFileDevice* held asm("esi")=self;
    struct ServiceArguments {
        unsigned table;
        unsigned callback;
        unsigned open;
        unsigned completion;
    };
    const ServiceArguments args{BaseTable(), reinterpret_cast<unsigned>(ServiceCallback()),
        CodeAddress(0x00862d36), CodeAddress(0x007c5e60)};
    // The outgoing timer arguments remain on the stack until the table is published.
    asm volatile("push $0\n\tpush $100\n\tpush $5\n\tpush %c[callback](%[base])\n\t"
      "mov %c[table](%[base]),%%eax\n\tmov %%eax,(%%esi)\n\tmov %c[open](%[base]),%%eax\n\t"
      "mov %%eax,4(%%esi)\n\tmov %c[completion](%[base]),%%eax\n\tmov %%eax,8(%%esi)\n\t"
      "movl $0,12(%%esi)\n\tcall %P[timerRegister]\n\tmov %[finalTable],%%eax\n\ttest %%eax,%%eax\n\tjz 1f\n\tmov %%eax,(%%esi)\n1:\tadd $16,%%esp"
      : "+S"(held) : [base] "D"(&args),
        [table] "i"(offsetof(ServiceArguments, table)),
        [callback] "i"(offsetof(ServiceArguments, callback)),
        [open] "i"(offsetof(ServiceArguments, open)),
        [completion] "i"(offsetof(ServiceArguments, completion)),
        [timerRegister] "i"(&thread::CooperativeTimers::Register),
        [finalTable] "r"(tableBeforeCleanup)
      : "eax","ecx","edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
}
__attribute__((noipa,optimize("no-omit-frame-pointer")))
unsigned RemoveService(AudioFileDevice* self) {
    register AudioFileDevice* held asm("esi")=self;
    const unsigned table=BaseTable(),callback=reinterpret_cast<unsigned>(ServiceCallback());
    unsigned answer;
    asm volatile("push %[callback]\n\tmov %[table],%%eax\n\tmov %%eax,(%%esi)\n\t"
      "movl $0,4(%%esi)\n\tmovl $0,8(%%esi)\n\tmovl $0,12(%%esi)\n\t"
      "call %P[remove]\n\tadd $4,%%esp\n\tmov %%esi,%%ecx\n\tcall %P[base]"
      : "+S"(held),"=a"(answer) : [table] "r"(table),[callback] "r"(callback),[remove] "i"(&thread::CooperativeTimers::Remove),[base] "i"(&AudioFileDevice::RestoreRetiredBase)
      : "ecx","edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
    return answer;
}
__attribute__((noipa,optimize("no-omit-frame-pointer")))
void DeleteInstalled(AudioFileDevice* self) {
    volatile unsigned frameAnchor=0; // Keep a real EBP frame through the hidden RET4 call.
    register AudioFileDevice* held asm("esi")=self;
    asm volatile("mov (%%esi),%%eax\n\tpush $1\n\tmov %%esi,%%ecx\n\tcall *(%%eax)"
      : "+S"(held) : [anchor] "m"(frameAnchor) : "eax","ecx","edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
}
}
AudioFileDevice* NFS_THISCALL AudioFileDevice::InitializeBase(AudioFileDevice* self) {
    auto* const fields = static_cast<volatile AudioFileDevice*>(self);
    fields->openCallback = 0;
    fields->completionCallback = 0;
    fields->callbackContext = 0;
    fields->table = NFS_AT(rdata_008C5FD8, 0x9c);
    return self;
}

void NFS_THISCALL AudioFileDevice::RestoreRetiredBase(AudioFileDevice*) {
    // RemoveService relays the complete EAX left by timer removal.
    asm volatile("movl $%c[table], (%%ecx)\n\tret"
                 : : [table] "i"(NFS_AT(rdata_008C5FD8, 0x68)) : "memory");
}

void AudioFileDevice::Install(bool async) {
    auto* const old=reinterpret_cast<AudioFileDevice*>(LoadWord(*reinterpret_cast<volatile unsigned*>(NFS_AT(bss_009C29A8))));
    if(old)DeleteInstalled(old);
    auto* const made=static_cast<AudioFileDevice*>(AudioGroupRegistry::Allocate(sizeof(AudioFileDevice)));
    if(made) {
        InitializeBase(made);
        // Unlike the standalone derived constructor, installer BD50 publishes
        // its derived table while Register's four words are still pending.
        RegisterService(made,async?AsyncTable():0);
    }
    *reinterpret_cast<AudioFileDevice* volatile*>(NFS_AT(bss_009C29A8))=made;
}
AudioFileDevice* AudioFileDevice::Construct(bool async) {
    InitializeBase(this);
    RegisterService(this,0);
    if(async) static_cast<volatile AudioFileDevice*>(this)->table=AsyncTable();
    return this;
}
unsigned AudioFileDevice::Destroy(){return RemoveService(this);}
AudioFileDevice* AudioFileDevice::Delete(volatile unsigned* words){
    Destroy();
    if((static_cast<unsigned char>(words[0])&1)!=0) AudioGroupRegistry::Free(this);
    return this;
}
unsigned AudioFileDevice::SetOpen(unsigned word){static_cast<volatile AudioFileDevice*>(this)->openCallback=word;return word;}
unsigned AudioFileDevice::SetCompletion(unsigned word){static_cast<volatile AudioFileDevice*>(this)->completionCallback=word;return word;}
unsigned AudioFileDevice::SetContext(unsigned word){static_cast<volatile AudioFileDevice*>(this)->callbackContext=word;return word;}
unsigned AudioFileDevice::SetAsynchronous(unsigned word){static_cast<volatile AudioFileDevice*>(this)->asynchronous=word;return word;}
unsigned AudioFileDevice::Asynchronous() const{return static_cast<const volatile AudioFileDevice*>(this)->asynchronous;}
}

NFS_BIND_CODE(0x0082bee0, nfs::audio::AudioFileDevice::InitializeBase);
NFS_DIAGNOSTIC_CODE(0x0082bee0, nfs::audio::AudioFileDevice::InitializeBase);

NFS_BIND_CODE(0x0082bf00, nfs::audio::AudioFileDevice::RestoreRetiredBase);
NFS_DIAGNOSTIC_CODE(0x0082bf00, nfs::audio::AudioFileDevice::RestoreRetiredBase);
