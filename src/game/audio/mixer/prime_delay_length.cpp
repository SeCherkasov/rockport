#if !defined(__x86_64__)
#include "game/audio/mixer/prime_delay_length.h"
#include "core/hook.h"

namespace nfs::audio {
namespace {
int Signed(unsigned value) { return __builtin_bit_cast(int, value); }
unsigned Remainder(unsigned value, unsigned divisor) {
    unsigned answer;
    // Keep the original signed IDIV boundary, including exceptional inputs.
    asm volatile("cdq\n\tidiv %[divisor]"
        : "+a"(value), "=&d"(answer)
        : [divisor] "r"(divisor) : "cc", "memory");
    return answer;
}
} // namespace

__attribute__((noipa, force_align_arg_pointer))
unsigned long long PrimeDelayLength::RootIncoming(const volatile unsigned* value) {
    unsigned next = 0u;
    for (;;) {
        const unsigned square = next * next;
        ++next;
        const int input = Signed(*value); // The native S+4 word is read each time.
        if (Signed(square) == input)
            return (static_cast<unsigned long long>(next) << 32) | (next - 1u);
        if (Signed(square) > input)
            return (static_cast<unsigned long long>(next) << 32) | (next - 2u);
    }
}

__attribute__((noipa, force_align_arg_pointer))
void PrimeDelayLength::SelectScaled(unsigned scaled, Selection* reply) {
    unsigned candidate = Signed(scaled) < 3 ? 3u : scaled;
    for (;;) {
        const unsigned limit = static_cast<unsigned>(SquareRoot(Signed(candidate))) + 1u;
        if (Signed(limit) < 2) continue;
        unsigned divisor = 2u;
        for (;;) {
            const unsigned remainder = Remainder(candidate, divisor);
            if (remainder == 0u) {
                ++candidate; // Native INC wraps; restart with a new root bound.
                break;
            }
            if (divisor == limit) {
                reply->length = candidate;
                reply->limit = limit;
                reply->remainder = remainder;
                return;
            }
            ++divisor;
            if (Signed(divisor) > Signed(limit)) break;
        }
    }
}

// The root's physical ECX reply is the post-incremented trial count; EDX
// remains incoming. Its input is still the original S+4 cell.
__attribute__((naked, noipa))
int PrimeDelayLength::SquareRoot(int) {
    asm volatile("push %%edx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 2,-8\n\t"
        "lea 8(%%esp),%%eax\n\tsub $16,%%esp\n\t.cfi_adjust_cfa_offset 16\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[root]\n\t"
        "lea 20(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -20\n\tmov %%edx,%%ecx\n\t"
        "pop %%edx\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 2\n\tret"
        :: [root] "i"(&RootIncoming) : "memory");
}

// The wrapped product and signed divide precede the original ESI S-4 and
// EDI S-8 saves. Private result/argument cells stay below those native homes.
__attribute__((naked, noipa))
int PrimeDelayLength::Select(int, int) {
    asm volatile("mov 4(%%esp),%%eax\n\timul 8(%%esp),%%eax\n\tcdq\n\t"
        "mov $1000,%%ecx\n\tidiv %%ecx\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\t"
        "push %%edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 7,-12\n\t"
        "sub $32,%%esp\n\t.cfi_adjust_cfa_offset 32\n\tlea 16(%%esp),%%ecx\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[select]\n\tlea 8(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "mov 16(%%esp),%%eax\n\tmov 20(%%esp),%%ecx\n\tmov 24(%%esp),%%edx\n\t"
        "lea 32(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -32\n\t"
        "pop %%edi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 7\n\t"
        "pop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\tret"
        :: [select] "i"(&SelectScaled) : "memory");
}

// Keep the immediate consumer's two native outgoing words and late POPs.
__attribute__((naked, noipa))
int PrimeDelayLength::Aligned(int, int) {
    asm volatile("mov 8(%%esp),%%eax\n\tpush $16\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pop %%ecx\n\t.cfi_adjust_cfa_offset -4\n\tcdq\n\tidiv %%ecx\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpush 8(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[select]\n\tpop %%ecx\n\t.cfi_adjust_cfa_offset -4\n\t"
        "pop %%ecx\n\t.cfi_adjust_cfa_offset -4\n\tshl $4,%%eax\n\tret"
        :: [select] "i"(&Select) : "memory");
}
} // namespace nfs::audio

NFS_BIND_CODE(0x00827a61, nfs::audio::PrimeDelayLength::SquareRoot);
NFS_DIAGNOSTIC_CODE(0x00827a61, nfs::audio::PrimeDelayLength::SquareRoot);
NFS_BIND_CODE(0x00827a79, nfs::audio::PrimeDelayLength::Select);
NFS_DIAGNOSTIC_CODE(0x00827a79, nfs::audio::PrimeDelayLength::Select);
NFS_BIND_CODE(0x008263c7, nfs::audio::PrimeDelayLength::Aligned);
NFS_DIAGNOSTIC_CODE(0x008263c7, nfs::audio::PrimeDelayLength::Aligned);

#endif
