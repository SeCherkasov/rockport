#include "game/containers/packed_bit_fields.h"

namespace nfs::containers {
namespace {
using Word = unsigned __attribute__((may_alias));
volatile Word& Cell(unsigned address) {
    return *reinterpret_cast<volatile Word*>(address);
}
volatile unsigned char& Byte(unsigned address) {
    return *reinterpret_cast<volatile unsigned char*>(address);
}
unsigned Address(const volatile void* pointer) {
    return reinterpret_cast<unsigned>(pointer);
}
unsigned Overflow(unsigned position, unsigned width) {
    const unsigned wrapped = position + width - 32u;
    return static_cast<int>(wrapped) < 0 ? 0u : wrapped;
}
unsigned ReverseField(unsigned bits, unsigned width) {
    unsigned value = 0u;
    for (unsigned index = 0; static_cast<int>(index) < static_cast<int>(width); ++index) {
        value = value + value;
        value |= (bits >> (index & 31u)) & 1u;
    }
    return value;
}
unsigned char ReverseByte(unsigned char whole) {
    unsigned char high = static_cast<unsigned char>(whole & 0x40u);
    high = static_cast<unsigned char>(high | (whole >> 2));
    high = static_cast<unsigned char>(high >> 2);
    high = static_cast<unsigned char>(high | (whole & 0x20u));
    high = static_cast<unsigned char>(high >> 2);
    high = static_cast<unsigned char>(high | (whole & 0x10u));
    unsigned char low = static_cast<unsigned char>(whole & 2u);
    low = static_cast<unsigned char>(low | (whole << 2));
    low = static_cast<unsigned char>(low << 2);
    low = static_cast<unsigned char>(low | (whole & 4u));
    low = static_cast<unsigned char>(low << 2);
    low = static_cast<unsigned char>(low | (whole & 8u));
    return static_cast<unsigned char>((high >> 1) | static_cast<unsigned char>(low << 1));
}
}  // namespace

__attribute__((noipa, force_align_arg_pointer))
unsigned PackedBitFields::WriteIncoming(volatile unsigned* value, unsigned base,
                                         unsigned bit) {
    const unsigned aligned = ((bit >> 3) + base) & 0xfffffffcu;
    const unsigned position = base * 8u - aligned * 8u + bit;
    // Width and value are late reads from the actual incoming packet.
    const unsigned width = Cell(Address(value) + 12u);
    const unsigned overflow = Overflow(position, width);
    const unsigned held = Cell(aligned);
    const unsigned mask = 0xffffffffu >> ((32u - (width - overflow)) & 31u);
    const unsigned supplied = Cell(Address(value));
    Cell(aligned) = (held & ~(mask << (position & 31u))) |
                    ((supplied & mask) << (position & 31u));
    if (static_cast<int>(overflow) > 0) {
        const unsigned shift = (32u - overflow) & 31u;
        const unsigned next = Cell(aligned + 4u);
        Cell(aligned + 4u) = (next & (0xffffffffu >> shift)) | (supplied >> shift);
    }
    return aligned;
}

__attribute__((noipa, force_align_arg_pointer))
unsigned PackedBitFields::PrepareField(Field* field, volatile unsigned* buffer,
                                        unsigned cursor) {
    const unsigned width = Cell(cursor + 4u);
    const unsigned base = Cell(Address(buffer));
    const unsigned bit = Cell(cursor + 8u);
    const unsigned aligned = ((bit >> 3) + base) & 0xfffffffcu;
    const unsigned position = base * 8u - aligned * 8u + bit;
    const unsigned overflow = Overflow(position, width);
    // Native locals S-8 and S-4 are observable before subsequent word reads.
    Cell(Address(buffer) - 12u) = bit;
    const unsigned mask = 0xffffffffu >> ((overflow - width + 32u) & 31u);
    const unsigned word = Cell(aligned);
    Cell(Address(buffer) - 8u) = word;
    unsigned bits = (Cell(Address(buffer) - 8u) >> (position & 31u)) & mask;
    if (static_cast<int>(overflow) > 0) {
        bits |= Cell(aligned + 4u) << ((32u - overflow) & 31u);
    }
    field->width = width;
    field->cursor = cursor + 8u;
    field->overflow = overflow;
    field->bits = bits;
    return ReverseField(bits, width);
}

__attribute__((noipa, force_align_arg_pointer))
unsigned PackedBitFields::ReverseBytes(unsigned span, volatile unsigned* buffer) {
    unsigned reply = static_cast<int>(span) > 0 ? ((span - 1u) >> 3) + 1u : 0u;
    // EBP has already been popped; the original buffer slot is read afresh.
    unsigned cursor = Cell(Address(buffer));
    const unsigned end = cursor + reply;
    while (cursor < end) {
        const unsigned char whole = Byte(cursor);
        Byte(cursor) = ReverseByte(whole);
        // The byte loop changes AL only; retain the high 24 physical EAX bits.
        reply = (reply & 0xffffff00u) | (whole & 8u);
        ++cursor;
    }
    return reply;
}

// Keep the native saved cells, late width/value reads, and final bare RET.
__attribute__((naked, noipa))
unsigned PackedBitFields::WriteRun(unsigned, unsigned, unsigned, unsigned) {
    asm volatile(
        "mov 12(%%esp),%%ecx\n\tmov 8(%%esp),%%edx\n\t"
        "push %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 3,-8\n\t"
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-12\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-16\n\t"
        "push %%edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 7,-20\n\t"
        "lea 20(%%esp),%%eax\n\tsub $48,%%esp\n\t.cfi_adjust_cfa_offset 48\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[write]\n\t"
        "lea 60(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -60\n\t"
        "pop %%edi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 7\n\t"
        "pop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\t"
        "pop %%ebp\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 5\n\t"
        "pop %%ebx\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 3\n\tret"
        :: [write] "i"(&WriteIncoming) : "memory");
}

// Only native frame/packet orchestration is raw. C++ owns field extraction,
// reversal, cross-word publication and byte-order conversion.
__attribute__((naked, noipa))
unsigned PackedBitFields::ReverseFields(void*, int, ...) {
    asm volatile(
        "mov 8(%%esp),%%eax\n\tsub $12,%%esp\n\t.cfi_adjust_cfa_offset 12\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-20\n\t"
        "xor %%esi,%%esi\n\txor %%ecx,%%ecx\n\ttest %%eax,%%eax\n\tjle 3f\n\t"
        ".cfi_remember_state\n\t"
        "push %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 3,-24\n\t"
        "push %%edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 7,-28\n\t"
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-32\n\t"
        "lea 36(%%esp),%%ebp\n\tmov %%eax,16(%%esp)\n\t"
        "1: lea 32(%%esp),%%edx\n\tlea -92(%%esp),%%ecx\n\t"
        "sub $96,%%esp\n\t.cfi_adjust_cfa_offset 96\n\t"
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[prepare]\n\t"
        "mov 16(%%esp),%%esi\n\tmov 20(%%esp),%%ebp\n\t"
        "mov 24(%%esp),%%ebx\n\tmov 28(%%esp),%%edi\n\t"
        "lea 108(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -108\n\t"
        "mov 20(%%esp),%%ecx\n\tmov 32(%%esp),%%edx\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[write]\n\t"
        "mov 32(%%esp),%%eax\n\tadd $16,%%esp\n\t.cfi_adjust_cfa_offset -16\n\t"
        "dec %%eax\n\tmov %%eax,16(%%esp)\n\tjne 1b\n\t"
        "mov 20(%%esp),%%ecx\n\tadd %%ecx,%%esi\n\t"
        "pop %%ebp\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 5\n\t"
        "lea 28(%%esp),%%eax\n\tsub $96,%%esp\n\t.cfi_adjust_cfa_offset 96\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[bytes]\n\t"
        "lea 104(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -104\n\t"
        "pop %%edi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 7\n\t"
        "pop %%ebx\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 3\n\t"
        "3: .cfi_restore_state\n\t"
        "pop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\t"
        "add $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\tret"
        :: [prepare] "i"(&PrepareField), [write] "i"(&WriteRun),
           [bytes] "i"(&ReverseBytes) : "memory");
}
}  // namespace nfs::containers
