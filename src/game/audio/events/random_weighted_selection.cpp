#include "game/audio/events/random_weighted_selection.h"
#include "core/hook.h"

namespace nfs::audio {
unsigned AdvanceCounter_81eb58();
namespace {
using Word = unsigned __attribute__((may_alias));
using SignedWord = int __attribute__((may_alias));
volatile Word& Cell(unsigned address) {
    return *reinterpret_cast<volatile Word*>(address);
}
int Count(unsigned state) {
    return *reinterpret_cast<volatile SignedWord*>(state + 8u);
}
} // namespace

// The early count gate and actual conditional EBX home belong to Update.
// The weights base is captured after the random callback. Each comparison
// rereads the signed count; signed weight bytes accumulate with DWORD wrap.
unsigned RandomWeightedSelection::Choose(void* state, unsigned weights,
                                          unsigned draw) {
    const unsigned record = reinterpret_cast<unsigned>(state);
    unsigned sum = 0u;
    unsigned index = 0u;
    do {
        const int weight = *reinterpret_cast<volatile signed char*>(weights + index + 0x10u);
        sum += static_cast<unsigned>(weight);
        if (sum > draw) {
            const unsigned selected = Cell(record + 4u) + index;
            Cell(record + 12u) = selected;
            return selected; // Physical ECX of the native successful search.
        }
        ++index;
    } while (__builtin_bit_cast(int, index) < Count(record));
    return weights; // Native ECX stays at the captured source without a match.
}

// Own ESI/EDI and conditional EBX homes stay at S-4/S-8/S-C. The random
// callback sees its original native return/stack packet. Only the C++ walk
// uses a private, realigned helper frame; its packet is not a native home.
unsigned RandomWeightedSelection::Update(void*) {
    asm volatile(
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\t"
        "mov 8(%%esp),%%esi\n\tpush %%edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 7,-12\n\t"
        "xor %%edi,%%edi\n\tcmp %%edi,16(%%esi)\n\tje 2f\n\t"
        "call %P[random]\n\tpush $100\n\t.cfi_adjust_cfa_offset 4\n\t"
        "xor %%edx,%%edx\n\tpop %%ecx\n\t.cfi_adjust_cfa_offset -4\n\tdiv %%ecx\n\t"
        "mov (%%esi),%%ecx\n\txor %%eax,%%eax\n\tcmp %%edi,8(%%esi)\n\tjle 2f\n\t"
        "push %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 3,-16\n\t"
        "sub $96,%%esp\n\t.cfi_adjust_cfa_offset 96\n\t"
        "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\tpush %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[choose]\n\t"
        "add $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\t"
        "mov %%eax,%%ecx\n\tpop %%edx\n\t.cfi_adjust_cfa_offset -4\n\t"
        "add $96,%%esp\n\t.cfi_adjust_cfa_offset -96\n\t"
        "pop %%ebx\n\t.cfi_restore 3\n\t.cfi_adjust_cfa_offset -4\n\t"
        "2: mov 12(%%esi),%%eax\n\t"
        "pop %%edi\n\t.cfi_restore 7\n\t.cfi_adjust_cfa_offset -4\n\t"
        "pop %%esi\n\t.cfi_restore 6\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: [random] "i"(&AdvanceCounter_81eb58), [choose] "i"(&Choose) : "memory");
}
} // namespace nfs::audio

NFS_BIND_CODE(0x00819ace, nfs::audio::RandomWeightedSelection::Update);
NFS_DIAGNOSTIC_CODE(0x00819ace, nfs::audio::RandomWeightedSelection::Update);
