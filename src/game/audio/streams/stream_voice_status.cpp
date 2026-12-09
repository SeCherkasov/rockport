#include "game/audio/device/audio_callback_registry_storage.h"
#include "game/audio/streams/stream_voice_status.h"
#include "game/audio/voices/stream_voice_pool.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"

namespace nfs::audio {
namespace {
using Word = unsigned __attribute__((may_alias));
using Half = unsigned short __attribute__((may_alias));
using Byte = unsigned char __attribute__((may_alias));
volatile Word& Cell(unsigned address) {
    return *reinterpret_cast<volatile Word*>(address);
}
unsigned Count(unsigned record) {
    return *reinterpret_cast<volatile Half*>(record + 0x14u);
}
unsigned Quotient(unsigned scaled, unsigned divisor) {
    unsigned remainder;
    // A callback can invalidate the earlier nonzero gate. Keep hardware DIV
    // at this boundary, including divide-by-zero, without C++ undefined behavior.
    asm volatile("xor %%edx,%%edx\n\tdiv %[divisor]"
        : "+a"(scaled), "=&d"(remainder)
        : [divisor] "r"(divisor) : "cc", "memory");
    return scaled;
}
} // namespace

__attribute__((noipa, force_align_arg_pointer))
unsigned StreamVoiceStatus::Begin(unsigned output) {
    Cell(output + 8u) = 0u;
    Cell(output + 4u) = 0u;
    Cell(output) = 0u;
    return *reinterpret_cast<volatile Byte*>(NFS_ADDR(AudioCallbackState().library.ready)) != 0u;
}

__attribute__((noipa, force_align_arg_pointer))
unsigned long long StreamVoiceStatus::Describe(unsigned record, unsigned output) {
    const unsigned stream = Cell(record + 0x128u);
    Cell(output) = stream;
    if (stream == 0u) return 0u;
    const unsigned channel = Cell(record + 0x120u);
    const unsigned voice = Cell(channel + 0xcu);
    Cell(output + 4u) = voice;
    if (Count(record) == 0u) return 0u;
    const unsigned measure = Cell(record + 8u);
    return static_cast<unsigned long long>(measure) << 32 | 1u;
}

__attribute__((noipa, force_align_arg_pointer))
unsigned StreamVoiceStatus::PublishMeasured(unsigned record, unsigned output,
                                            unsigned measured) {
    const unsigned scaled = measured * 1000u;
    const unsigned divisor = Count(record); // Deliberately reread after the call.
    const unsigned rate = Quotient(scaled, divisor);
    Cell(output + 8u) = rate;
    return rate;
}

__attribute__((noipa, force_align_arg_pointer))
void StreamVoiceStatus::PublishFallback(unsigned info, unsigned output,
                                        unsigned samples) {
    const unsigned limited = samples <= 0x3d0900u ? samples : 0x3d0900u;
    const unsigned scaled = limited * 1000u;
    const unsigned span = Cell(info + 0x10u); // The sample query may change it.
    Cell(output + 8u) = Quotient(scaled, span);
}

// Only this front owns the actual EBX S-4, EDI S-8 and conditional ESI S-C
// homes. Provider packets retain their native one-word cells/return addresses;
// private helper packets stay below those cells. Inactive/missing error paths
// also retain the native PUSH-immediate/POP-EAX cells before their late POPs.
__attribute__((naked, noipa))
int StreamVoiceStatus::Query(int, void*) {
    asm volatile("push %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 3,-8\n\txor %%ebx,%%ebx\n\t"
        "push %%edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 7,-12\n\tmov 16(%%esp),%%edi\n\t"
        "sub $16,%%esp\n\t.cfi_adjust_cfa_offset 16\n\tpush %%edi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[begin]\n\tlea 20(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -20\n\t"
        "test %%eax,%%eax\n\tjnz 1f\n\tpush $-10\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pop %%eax\n\t.cfi_adjust_cfa_offset -4\n\tjmp 5f\n\t"
        "1: push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-16\n\t"
        "push 16(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\tcall " NFS_ASM_CODE(8503601) "\n\t"
        "mov %%eax,%%esi\n\tcmp %%ebx,%%esi\n\tpop %%ecx\n\t.cfi_adjust_cfa_offset -4\n\t"
        "jne 2f\n\tpush $-8\n\t.cfi_adjust_cfa_offset 4\n\tpop %%eax\n\t"
        ".cfi_adjust_cfa_offset -4\n\tjmp 4f\n\t"
        "2: sub $16,%%esp\n\t.cfi_adjust_cfa_offset 16\n\tpush %%edi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[describe]\n\t"
        "lea 24(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -24\n\ttest %%eax,%%eax\n\tje 3f\n\t"
        "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\tcall " NFS_ASM_CODE(8511522) "\n\t"
        "pop %%ecx\n\t.cfi_adjust_cfa_offset -4\n\t"
        "sub $16,%%esp\n\t.cfi_adjust_cfa_offset 16\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%edi\n\t.cfi_adjust_cfa_offset 4\n\tpush %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[measured]\n\tlea 28(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -28\n\t"
        "test %%eax,%%eax\n\tjne 3f\n\tpush 4(%%edi)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[voice]\n\tmov %%eax,%%ebx\n\tcmpl $0,16(%%ebx)\n\tpop %%ecx\n\t"
        ".cfi_adjust_cfa_offset -4\n\tje 3f\n\tpush (%%esi)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call " NFS_ASM_CODE(8792987) "\n\tpop %%ecx\n\t.cfi_adjust_cfa_offset -4\n\t"
        "sub $16,%%esp\n\t.cfi_adjust_cfa_offset 16\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%edi\n\t.cfi_adjust_cfa_offset 4\n\tpush %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[fallback]\n\tlea 28(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -28\n\t"
        "3: xor %%eax,%%eax\n\t4: pop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\t"
        "5: pop %%edi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 7\n\tpop %%ebx\n\t"
        ".cfi_adjust_cfa_offset -4\n\t.cfi_restore 3\n\tret"
        :: [begin] "i"(&Begin), [describe] "i"(&Describe), [measured] "i"(&PublishMeasured),
           [voice] "i"(&StreamVoicePool::Find), [fallback] "i"(&PublishFallback) : "memory");
}
} // namespace nfs::audio

NFS_BIND_CODE(0x0081ccaa, nfs::audio::StreamVoiceStatus::Query);
NFS_DIAGNOSTIC_CODE(0x0081ccaa, nfs::audio::StreamVoiceStatus::Query);
