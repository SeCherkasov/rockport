#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/audio/registry/audio_group_registry.h"
#include "game/math/scalar/integer_conversion_x87.h"
#include "game/audio/device/audio_file_device_detail.h"
#include "game/file/async/file_sync.h"
#include "game/thread/periodic_timer.h"
namespace nfs::audio {
using namespace file_device_detail;
namespace {
// Open's three words remain below Read's five and Close's two until ADD40.
__attribute__((noipa,optimize("no-omit-frame-pointer")))
void ReadWholeFile(unsigned name,unsigned bytes,void* buffer) {
    register void* heldBuffer asm("ebx")=buffer;
    register unsigned heldBytes asm("esi")=bytes;
    register unsigned nameOrHandle asm("edi")=name;
    asm volatile("push $0\n\tpush $1\n\tpush %%edi\n\tcall %P[open]\n\t"
      "push $0\n\tpush %%esi\n\tpush %%ebx\n\tmov %%eax,%%edi\n\t"
      "push $0\n\tpush %%edi\n\tcall %P[read]\n\t"
      "push $0\n\tpush %%edi\n\tcall %P[close]\n\tadd $40,%%esp"
      : "+b"(heldBuffer),"+S"(heldBytes),"+D"(nameOrHandle)
      : [open] "i"(&file::FileSync::OpenResult), [read] "i"(&file::FileSync::ReadResult),
        [close] "i"(&file::FileSync::CloseResult)
      : "eax","ecx","edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
}
// The native Query clears its temporary after all three Load words are pending.
__attribute__((noipa,optimize("no-omit-frame-pointer")))
void* LoadWithCounter(volatile unsigned* words) {
    unsigned counter;void* answer;
    register volatile unsigned* held asm("esi")=words;
    asm volatile("mov 4(%%esi),%%eax\n\tpush %%eax\n\tmov (%%esi),%%eax\n\t"
      "lea %[counter],%%edx\n\tpush %%edx\n\tpush %%eax\n\t"
      "movl $0,%[counter]\n\tcall %P[load]"
      : "+S"(held),[counter] "=m"(counter),"=a"(answer)
      : [load] "i"(&Load_82ba50)
      : "ecx","edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
    return answer;
}
__attribute__((noipa,optimize("no-omit-frame-pointer")))
void TakeCompleted(unsigned key,volatile unsigned* words) {
    register volatile unsigned* held asm("esi")=words;
    asm volatile("mov 4(%%esi),%%eax\n\tpush $0\n\tpush %%eax\n\tpush %[key]\n\t"
      "call %P[take]\n\tadd $12,%%esp"
      : "+S"(held) : [key] "m"(key),[take] "i"(&file::AsyncFileService::TakeResult)
      : "eax","ecx","edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
}
__attribute__((noipa,optimize("no-omit-frame-pointer")))
void* LoadSynchronously(AudioFileDevice* self,volatile unsigned* words) {
    volatile unsigned frameAnchor=0; // The virtual RET8 call has a pending two-word packet.
    register AudioFileDevice* held asm("esi")=self;
    register volatile unsigned* incoming asm("edi")=words;
    void* answer;
    asm volatile("mov 4(%%edi),%%ecx\n\tmov 8(%%edi),%%eax\n\t"
      "movl $0xbeefdeaf,(%%ecx)\n\tmov (%%edi),%%ecx\n\tmov (%%esi),%%edx\n\t"
      "push %%eax\n\tpush %%ecx\n\tmov %%esi,%%ecx\n\tcall *32(%%edx)"
      : "+S"(held),"+D"(incoming),"=a"(answer) : [anchor] "m"(frameAnchor)
      : "ecx","edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
    return answer;
}
// Alloc's size and ReadFile's three words remain pending through SetCallback.
__attribute__((noipa,optimize("no-omit-frame-pointer")))
void* QueueRead(unsigned name,unsigned bytes,volatile unsigned* words) {
    register unsigned heldName asm("ebx")=name;
    register unsigned heldBytes asm("edi")=bytes;
    register void* buffer asm("esi");
    const unsigned completion=CodeAddress(0x0082bb80);
    asm volatile("push %%edi\n\tcall %P[alloc]\n\tmov %%eax,%%esi\n\t"
      "push %%edi\n\tpush %%esi\n\tpush %%ebx\n\tcall %P[read]\n\t"
      "mov %[words],%%edx\n\tmov 4(%%edx),%%edx\n\tpush %[completion]\n\t"
      "push %%eax\n\tmov %%eax,(%%edx)\n\tcall %P[callback]\n\tadd $24,%%esp"
      : "+b"(heldName),"+D"(heldBytes),"=S"(buffer)
      : [words] "m"(words),[completion] "m"(completion),[alloc] "i"(&AudioGroupRegistry::Allocate),
        [read] "i"(&file::AsyncFileService::ReadFile),[callback] "i"(&file::AsyncFileService::SetCallback)
      : "eax","ecx","edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
    return buffer;
}
}
void* AudioFileDevice::Load(volatile unsigned* words) {
    unsigned bytes=LoadWord(words[2]);
    const unsigned name=LoadWord(words[0]);
    if(bytes==0) {bytes=FileSize(name);if(bytes==0)return nullptr;}
    void* const buffer=AudioGroupRegistry::Allocate(bytes);
    if(buffer)ReadWholeFile(name,bytes,buffer);
    auto* const count=reinterpret_cast<volatile unsigned*>(LoadWord(words[1]));
    *count=*count+1u;
    return buffer;
}
void* AudioFileDevice::Query(volatile unsigned* words){return LoadWithCounter(words);}
int AudioFileDevice::Resolve(volatile unsigned* words) {
    const unsigned key=LoadWord(words[0]);
    if(key==0xbeefdeaf)return 1;
    const int found=file::AsyncFileService::IsDone(static_cast<int>(key));
    if(found==-1)return 1;
    if(found==1)TakeCompleted(key,words);
    return found==1;
}
void* AudioFileDevice::LoadAsync(volatile unsigned* words) {
    using IsAsync=int NFS_THISCALL(void*);
    const unsigned heldTable=LoadWord(table);
    auto* isAsync=reinterpret_cast<IsAsync*>(LoadWord(*reinterpret_cast<volatile unsigned*>(heldTable+0x30)));
    if(isAsync(this)==0)return LoadSynchronously(this,words);
    const unsigned name=LoadWord(words[0]);
    unsigned bytes=LoadWord(words[2]);
    if(static_cast<int>(bytes)<=0)bytes=FileSize(name);
    return QueueRead(name,bytes,words);
}
unsigned AudioFileDevice::Offset(unsigned record){return static_cast<unsigned>(Offset_4b2b70(static_cast<int>(record),0,0))+0x1800u;}
unsigned long long NFS_STDCALL AudioFileDevice::ExistsNative(const char* path) {
    const auto reply = file::FileSync::ExistsWithDefaultPriority(path);
    // The native audio callback widens AL to EAX and leaves EDX alone.
    return (reply & 0xffffffff00000000ull) | static_cast<unsigned char>(reply);
}
unsigned AudioFileDevice::FileSize(unsigned name){return CodeAt<unsigned(unsigned)>(0x007f01f3)(name);}
__attribute__((noipa,optimize("no-omit-frame-pointer")))
unsigned long long AudioFileDevice::MillisecondsRaw() {
    unsigned ticks;unsigned long long answer;
    const auto* rate=&thread::PeriodicTimer::RateCell();
    const auto* scale=reinterpret_cast<const volatile float*>(NFS_AT(sharedMillisecondsPerSecond));
    asm volatile("call %P[tick]\n\tmov %%eax,%[ticks]\n\tfildl %[ticks]\n\t"
      "mov %[rate],%%ecx\n\tfidivl (%%ecx)\n\tmov %[scale],%%ecx\n\tfmuls (%%ecx)\n\tcall %P[truncate]"
      : "=A"(answer),[ticks] "=m"(ticks)
      : [tick] "i"(&file::CurrentTick),[rate] "m"(rate),[scale] "m"(scale),[truncate] "i"(&::nfs::math::TruncateX87ToInt64)
      : "ecx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
    return answer;
}
}
