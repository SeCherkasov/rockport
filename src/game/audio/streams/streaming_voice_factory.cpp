#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/audio/registry/audio_group_registry.h"
#include "game/math/scalar/integer_conversion_x87.h"
#include "game/audio/streams/streaming_voice_detail.h"
namespace nfs::audio {
using namespace stream_detail;
namespace {
struct StreamCapacity { unsigned step; unsigned size; };
__attribute__((noipa,optimize("no-omit-frame-pointer")))
bool HasZeroDuration(volatile unsigned* words) {
    unsigned char equal;
    const void* zero=&::nfs::copy::raw::sharedFloatZero;
    asm volatile("mov %[words],%%edx\n\tmov %[zero],%%eax\n\tflds (%%eax)\n\tflds 8(%%edx)\n\tfucompp\n\tfnstsw %%ax\n\ttest $0x44,%%ah\n\tsetnp %[equal]"
      : [equal] "=qm"(equal) : [words] "m"(words),[zero] "m"(zero)
      : "eax","edx","cc","memory","st","st(1)");
    return equal!=0;
}
// The first conversion consumes ST0; FILD of the physical rate cell precedes
// the integer step calculation and the second wide product/conversion.
__attribute__((noipa,optimize("no-omit-frame-pointer")))
StreamCapacity MeasureCapacity(volatile unsigned* words) {
    register unsigned step asm("esi"); unsigned size;
    const void* negativeFifteen=&::nfs::copy::raw::sharedFloatNegative15;
    const void* thousand=&::nfs::copy::raw::sharedMillisecondsPerSecond;
    asm volatile(
        "mov %[words],%%ecx\n\tflds 8(%%ecx)\n\tmov %[negative],%%edx\n\tfmuls (%%edx)\n\t"
        "call %P[convert]\n\tmov %[words],%%ecx\n\tfildl 12(%%ecx)\n\t"
        "mov $1,%%esi\n\tsub %%eax,%%esi\n\tfmuls 8(%%ecx)\n\t"
        "mov %[thousand],%%edx\n\tfmuls (%%edx)\n\tcall %P[convert]"
      : "=S"(step),"=a"(size)
      : [words] "m"(words),[negative] "m"(negativeFifteen),[thousand] "m"(thousand),[convert] "i"(&::nfs::math::TruncateX87ToInt64)
      : "ecx","edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
    return {step,size};
}
__attribute__((noipa,optimize("no-omit-frame-pointer")))
int MinimumCapacity(unsigned format) {
    unsigned answer; const void* deviceCell=&::nfs::copy::raw::bss_009C29A8;
    asm volatile("mov %[cell],%%eax\n\tmov (%%eax),%%ecx\n\tmov (%%ecx),%%eax\n\tpush %[format]\n\tcall *0x14(%%eax)"
      : "=a"(answer) : [cell] "m"(deviceCell),[format] "m"(format)
      : "ecx","edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
    return static_cast<int>(answer);
}
// Keep the header's two caller-cleaned words pending through allocation.
__attribute__((noipa,optimize("no-omit-frame-pointer")))
void* AllocatePayload(unsigned format,StreamCapacity& capacity) {
    register unsigned size asm("esi")=capacity.size; void* block;
    const unsigned step=capacity.step;
    asm volatile("push %[step]\n\tpush %[format]\n\tcall %P[header]\n\tadd %%eax,%%esi\n\tpush %%esi\n\tcall %P[allocate]\n\tadd $12,%%esp"
      : "=a"(block),"+S"(size)
      : [step] "m"(step),[format] "m"(format),[header] "i"(&VoicePair_81d55b),[allocate] "i"(&AudioGroupRegistry::Allocate)
      : "ecx","edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
    capacity.size=size; return block;
}
__attribute__((noipa,optimize("no-omit-frame-pointer")))
int OpenPayload(StreamingVoice* self,volatile unsigned* words,void* block,const StreamCapacity& capacity) {
    register StreamingVoice* held asm("esi")=self; unsigned answer;
    const unsigned step=capacity.step,size=capacity.size;
    asm volatile("mov %[words],%%eax\n\tmov 4(%%eax),%%eax\n\tpush %[size]\n\tmov (%%esi),%%edx\n\tpush %[block]\n\tpush %[step]\n\tpush %%eax\n\tmov %%esi,%%ecx\n\tcall *0x58(%%edx)\n\tpush %%eax\n\tcall %P[open]\n\tadd $20,%%esp"
      : "=a"(answer),"+S"(held)
      : [words] "m"(words),[size] "m"(size),[step] "m"(step),[block] "m"(block),[open] "i"(&Play_81cb57)
      : "ecx","edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
    return static_cast<int>(answer);
}
__attribute__((noipa,optimize("no-omit-frame-pointer")))
void PublishPayload(StreamingVoice* self,int handle,void* block) {
    register StreamingVoice* held asm("esi")=self;
    asm volatile("mov (%%esi),%%edx\n\tpush %[block]\n\tpush %[handle]\n\tmov %%esi,%%ecx\n\tcall *0x8c(%%edx)"
      : "+S"(held) : [handle] "m"(handle),[block] "m"(block)
      : "eax","ecx","edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
}
}
int StreamingVoice::Create(volatile unsigned* words) {
    auto* block=static_cast<StreamingVoice*>(AudioGroupRegistry::Allocate(sizeof(StreamingVoice)));
    const unsigned heldFormat=words[1];
    StreamingVoice* object=block?ConstructStreaming_82adb0(block,heldFormat):nullptr;
    if(!HasZeroDuration(words)) {
        if(words[3]==0) words[3]=0x30;
        StreamCapacity capacity=MeasureCapacity(words);
        if(static_cast<int>(capacity.size)<MinimumCapacity(heldFormat))
            capacity.size=static_cast<unsigned>(MinimumCapacity(heldFormat));
        void* payload=AllocatePayload(heldFormat,capacity);
        const int handle=payload?OpenPayload(object,words,payload,capacity):-0x6c;
        PublishPayload(object,handle,payload);
    }
    *reinterpret_cast<StreamingVoice* volatile*>(words[0])=object;
    return 0;
}
}
