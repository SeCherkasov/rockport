#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/audio/streams/streaming_voice_detail.h"
#include "game/math/scalar/integer_conversion_x87.h"
#include "game/video/original_data/objects.h"
namespace nfs::audio {
using namespace stream_detail;
namespace {
// The converter consumes ST0 while the common multiplier stays in ST1.
// Each next FILD precedes publication of the preceding result; this also
// preserves overlapping counter memory observed by the conversion hook.
__attribute__((noipa,optimize("no-omit-frame-pointer")))
void ConvertCounters(StreamingVoice* self,volatile unsigned* words,unsigned first,int second) {
    register StreamingVoice* held asm("esi")=self;
    const void* unit=&::nfs::copy::raw::rdata_008C5FD0;
    const void* inverse=&::nfs::copy::raw::rdata_008C5FC8;
    const void* zero=&::nfs::copy::raw::sharedDoubleZero;
    const void* unsignedBias=&::nfs::copy::raw::rdata_008C3870;
    asm volatile(
        "mov %[words],%%eax\n\t"
        "mov %[first],%%ecx\n\t"
        "test %%ecx,%%ecx\n\t"
        "jz 1f\n\t"
        "fildl (%%eax)\n\t"
        "mov %[unit],%%eax\n\t"
        "fdivrl (%%eax)\n\t"
        "jmp 2f\n\t"
        "1: mov %[zero],%%eax\n\t"
        "fldl (%%eax)\n\t"
        "2: mov %[second],%%eax\n\t"
        "test %%eax,%%eax\n\t"
        "jz 3f\n\t"
        "fildl %[second]\n\t"
        "mov %[inverse],%%eax\n\t"
        "fmull (%%eax)\n\t"
        "jmp 4f\n\t"
        "3: mov %[zero],%%eax\n\t"
        "fldl (%%eax)\n\t"
        "4: fmulp %%st,%%st(1)\n\t"
        "mov %[zero],%%eax\n\t"
        "fldl (%%eax)\n\t"
        "fld %%st(1)\n\t"
        "fucompp\n\t"
        "fnstsw %%ax\n\t"
        "test $0x44,%%ah\n\t"
        "jp 5f\n\t"
        "mov $0x7fffffff,%%eax\n\t"
        "mov %%eax,0x58(%%esi)\n\t"
        "mov %%eax,0x54(%%esi)\n\t"
        "mov %%eax,0x50(%%esi)\n\t"
        "mov %%eax,0x4c(%%esi)\n\t"
        "mov %%eax,0x48(%%esi)\n\t"
        "mov %%eax,0x44(%%esi)\n\t"
        "mov %%eax,0x40(%%esi)\n\t"
        "jmp 20f\n\t"
        "5: mov 0x40(%%esi),%%eax\n\t"
        "fildl 0x40(%%esi)\n\t"
        "test %%eax,%%eax\n\t"
        "jns 6f\n\t"
        "mov %[unsignedBias],%%eax\n\t"
        "faddl (%%eax)\n\t"
        "6: fmul %%st(1),%%st\n\t"
        "call %P[convert]\n\t"
        "fildl 0x44(%%esi)\n\t"
        "mov 0x44(%%esi),%%ecx\n\t"
        "test %%ecx,%%ecx\n\t"
        "mov %%eax,0x40(%%esi)\n\t"
        "jns 7f\n\t"
        "mov %[unsignedBias],%%eax\n\t"
        "faddl (%%eax)\n\t"
        "7: fmul %%st(1),%%st\n\t"
        "call %P[convert]\n\t"
        "fildl 0x48(%%esi)\n\t"
        "mov 0x48(%%esi),%%ecx\n\t"
        "test %%ecx,%%ecx\n\t"
        "mov %%eax,0x44(%%esi)\n\t"
        "jns 8f\n\t"
        "mov %[unsignedBias],%%eax\n\t"
        "faddl (%%eax)\n\t"
        "8: fmul %%st(1),%%st\n\t"
        "call %P[convert]\n\t"
        "fildl 0x4c(%%esi)\n\t"
        "mov %%eax,0x48(%%esi)\n\t"
        "mov 0x4c(%%esi),%%ecx\n\t"
        "test %%ecx,%%ecx\n\t"
        "jns 9f\n\t"
        "mov %[unsignedBias],%%eax\n\t"
        "faddl (%%eax)\n\t"
        "9: fmul %%st(1),%%st\n\t"
        "call %P[convert]\n\t"
        "fildl 0x50(%%esi)\n\t"
        "mov 0x50(%%esi),%%ecx\n\t"
        "test %%ecx,%%ecx\n\t"
        "mov %%eax,0x4c(%%esi)\n\t"
        "jns 10f\n\t"
        "mov %[unsignedBias],%%eax\n\t"
        "faddl (%%eax)\n\t"
        "10: fmul %%st(1),%%st\n\t"
        "call %P[convert]\n\t"
        "fildl 0x54(%%esi)\n\t"
        "mov 0x54(%%esi),%%ecx\n\t"
        "test %%ecx,%%ecx\n\t"
        "mov %%eax,0x50(%%esi)\n\t"
        "jns 11f\n\t"
        "mov %[unsignedBias],%%eax\n\t"
        "faddl (%%eax)\n\t"
        "11: fmul %%st(1),%%st\n\t"
        "call %P[convert]\n\t"
        "fildl 0x58(%%esi)\n\t"
        "mov %%eax,0x54(%%esi)\n\t"
        "fmul %%st(1),%%st\n\t"
        "call %P[convert]\n\t"
        "fildl 0x5c(%%esi)\n\t"
        "mov %%eax,0x58(%%esi)\n\t"
        "fmul %%st(1),%%st\n\t"
        "call %P[convert]\n\t"
        "20: mov %%eax,0x5c(%%esi)\n\t"
        "fstp %%st(0)\n\t"
      : "+S"(held)
      : [words] "m"(words), [first] "m"(first), [second] "m"(second),
        [unit] "m"(unit), [inverse] "m"(inverse), [zero] "m"(zero),
        [unsignedBias] "m"(unsignedBias), [convert] "i"(&::nfs::math::TruncateX87ToInt64)
      : "eax","ecx","edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
}
}
int StreamingVoice::Rescale(volatile unsigned* words) {
    auto* output=reinterpret_cast<volatile unsigned*>(words[0]);
    Describe_82a310(this,const_cast<unsigned*>(output));
    void* heldHeader=header;
    const unsigned first=Field<unsigned short>(heldHeader,0xc);
    const unsigned second=Field<unsigned short>(heldHeader,0xe);
    words[0]=first;
    if(first==0x1000 && second==first) return 1;
    ConvertCounters(this,words,first,static_cast<int>(second));
    CopyWords(output,reinterpret_cast<const volatile unsigned*>(&mark),14);
    return 1;
}
}
