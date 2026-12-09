#include "game/audio/events/shuffled_event_sequence.h"
#include "core/hook.h"

namespace nfs::audio {
unsigned AdvanceCounter_81eb58();
namespace {
using Word = unsigned __attribute__((may_alias));
using Half = unsigned short __attribute__((may_alias));
volatile Word& Cell(unsigned address) { return *reinterpret_cast<volatile Word*>(address); }
volatile Half& Short(unsigned address) { return *reinterpret_cast<volatile Half*>(address); }
volatile unsigned char& Byte(unsigned address) {
    return *reinterpret_cast<volatile unsigned char*>(address);
}
} // namespace

// One Fisher-Yates draw. The picked/position entries may alias record cells:
// publish the drawn value, then read the replacement, write the picked entry,
// and only then reread the position/current value for the second table store.
unsigned ShuffledEventSequence::SwapNext(void* sequence, unsigned position,
                                        unsigned pick) {
    const unsigned record = reinterpret_cast<unsigned>(sequence);
    if (Byte(record + 2u) == 1u) {
        const unsigned selected = record + pick + 16u;
        const unsigned drawn = Byte(selected);
        Cell(record + 12u) = drawn;
        const unsigned char replacement = Byte(record + position + 16u);
        Byte(selected) = replacement;
        const unsigned currentPosition = Short(record + 8u);
        const unsigned char current = Byte(record + 12u);
        Byte(record + currentPosition + 16u) = current;
    } else {
        const unsigned selected = record + pick * 2u + 16u;
        const unsigned drawn = Short(selected);
        Cell(record + 12u) = drawn;
        const unsigned short replacement = Short(record + position * 2u + 16u);
        Short(selected) = replacement;
        const unsigned currentPosition = Short(record + 8u);
        const unsigned short current = Short(record + 12u);
        Short(record + currentPosition * 2u + 16u) = current;
    }
    const unsigned bias = Cell(record + 4u);
    const unsigned value = Cell(record + 12u) + bias;
    Cell(record + 12u) = value;
    return pick; // Restore native physical EDX after the private helper call.
}

// The flag gate and random callback retain their native stack packet.
// Position is captured before the callback; held/count are read afterwards.
// Native DIV and the final increment/compare/late POPs/publications stay here.
unsigned ShuffledEventSequence::Draw(void*) {
    asm volatile(
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\t"
        "mov 8(%%esp),%%esi\n\tmovzwl (%%esi),%%eax\n\t"
        "cmpl $0,(%%eax,%%esi)\n\tjne 1f\n\t.cfi_remember_state\n\t"
        "mov 12(%%esi),%%eax\n\tpop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\tret\n\t"
        "1: .cfi_restore_state\n\tpush %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 3,-12\n\t"
        "push %%edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 7,-16\n\t"
        "movzwl 8(%%esi),%%edi\n\tcall %P[random]\n\t"
        "movsbl 3(%%esi),%%ecx\n\tmovzwl 10(%%esi),%%ebx\n\tsub %%ecx,%%ebx\n\t"
        "xor %%edx,%%edx\n\tsub %%edi,%%ebx\n\tdiv %%ebx\n\tadd %%edi,%%edx\n\t"
        "sub $96,%%esp\n\t.cfi_adjust_cfa_offset 96\n\t"
        "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\tpush %%edi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[swap]\n\t"
        "add $108,%%esp\n\t.cfi_adjust_cfa_offset -108\n\tmov %%eax,%%edx\n\txor %%ecx,%%ecx\n\t"
        "incw 8(%%esi)\n\tmovw 8(%%esi),%%cx\n\tcmpw 10(%%esi),%%cx\n\tmov 12(%%esi),%%eax\n\t"
        "pop %%edi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 7\n\t"
        "pop %%ebx\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 3\n\tjb 2f\n\t"
        "andw $0,8(%%esi)\n\tmovb $1,3(%%esi)\n\tjmp 3f\n\t"
        "2: movb $0,3(%%esi)\n\t3: pop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\tret"
        :: [random] "i"(&AdvanceCounter_81eb58), [swap] "i"(&SwapNext) : "memory", "cc");
}
} // namespace nfs::audio

NFS_BIND_CODE(0x00819a32, nfs::audio::ShuffledEventSequence::Draw);
NFS_DIAGNOSTIC_CODE(0x00819a32, nfs::audio::ShuffledEventSequence::Draw);
