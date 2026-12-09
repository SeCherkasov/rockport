#include "game/containers/packed_bit_field_reader.h"
#include "game/containers/packed_bit_fields.h"
#include "game/memory/release_transport.h"

namespace nfs::memory { void* AllocateRuntimeStorage(unsigned); }
namespace nfs::containers {
namespace {
using Word = unsigned __attribute__((may_alias));
volatile Word& Cell(unsigned address) { return *reinterpret_cast<volatile Word*>(address); }
unsigned Address(const volatile void* pointer) { return reinterpret_cast<unsigned>(pointer); }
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
void PackedBitFieldReader::CapturePairs(volatile unsigned* frame, unsigned count,
                                       unsigned widths, unsigned offsets) {
    const unsigned native = Address(frame);
    unsigned cursor = native + 44u;
    unsigned destination = offsets;
    const unsigned delta = widths - offsets;
    Cell(native + 20u) = count;
    do {
        const unsigned width = Cell(cursor + 4u);
        cursor += 4u;
        Cell(delta + destination) = width;
        const unsigned offset = Cell(cursor + 4u);
        cursor += 4u;
        Cell(destination) = offset;
        destination += 4u;
        const unsigned remaining = Cell(native + 20u) - 1u;
        Cell(native + 20u) = remaining;
        if (remaining == 0) break;
    } while (true);
}

__attribute__((noipa, force_align_arg_pointer))
void PackedBitFieldReader::ReverseStream(Stream* stream, volatile unsigned* frame,
                                        unsigned count, unsigned widths, unsigned offsets) {
    const unsigned native = Address(frame);
    const unsigned last = count * 4u - 4u;
    const unsigned offset = Cell(offsets + last);
    const unsigned span = offset + Cell(widths + last);
    const unsigned reach = static_cast<int>(span) > 0 ? ((span - 1u) >> 3) + 1u : 0u;
    const unsigned base = Cell(native + 40u);
    const unsigned end = base + reach;
    unsigned cursor = base;
    const bool traversed = cursor < end;
    while (cursor < end) {
        volatile unsigned char& byte = *reinterpret_cast<volatile unsigned char*>(cursor);
        const unsigned char whole = byte;
        byte = ReverseByte(whole);
        ++cursor;
    }
    // The byte loop changes BL, then reloads the original incoming S8 cell.
    stream->count = traversed ? Cell(native + 44u) : count;
    stream->base = base;
    stream->end = end;
    stream->cursor = cursor;
}

__attribute__((noipa, force_align_arg_pointer))
unsigned PackedBitFieldReader::ExtractField(Field* field, volatile unsigned* frame,
                                           unsigned base, unsigned cursor, unsigned delta) {
    const unsigned offset = Cell(delta + cursor);
    const unsigned width = Cell(cursor);
    const unsigned aligned = (base + (offset >> 3)) & 0xfffffffcu;
    const unsigned position = base * 8u - aligned * 8u + offset;
    const unsigned wrapped = position + width - 32u;
    const unsigned overflow = static_cast<int>(wrapped) < 0 ? 0u : wrapped;
    const unsigned mask = 0xffffffffu >> ((overflow - width + 32u) & 31u);
    const unsigned word = Cell(aligned);
    // Native S-4 is a published scratch cell, not a private word snapshot.
    Cell(Address(frame) + 32u) = word;
    unsigned bits = (Cell(Address(frame) + 32u) >> (position & 31u)) & mask;
    if (static_cast<int>(overflow) > 0) {
        bits |= Cell(aligned + 4u) << ((32u - overflow) & 31u);
    }
    unsigned value = 0u;
    for (unsigned bit = 0; static_cast<int>(bit) < static_cast<int>(width); ++bit) {
        value = value + value;
        value |= (bits >> (bit & 31u)) & 1u;
    }
    field->width = width;
    field->offset = offset;
    field->overflow = overflow;
    field->bits = bits;
    return value;
}

// Native cells and outgoing allocator/writer/free packets remain at their
// original offsets. Extra helper records live below the native frame and are
// completely unwound before a provider call or late saved-register POP.
__attribute__((naked, noipa))
unsigned PackedBitFieldReader::ReadFields(void*, int, ...) {
    asm volatile(
        "sub $20,%%esp\n\t"
        ".cfi_adjust_cfa_offset 20\n\t"
        "push %%ebx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 3,-28\n\t"
        "mov 32(%%esp),%%ebx\n\t"
        "test %%ebx,%%ebx\n\t"
        "jle 9f\n\t"
        ".cfi_remember_state\n\t"
        "push %%ebp\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 5,-32\n\t"
        "push %%esi\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 6,-36\n\t"
        "push %%edi\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 7,-40\n\t"
        "lea 0(,%%ebx,4),%%esi\n\t"
        "push %%esi\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %P[allocate]\n\t"
        "mov %%eax,%%ebp\n\t"
        "push %%esi\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "mov %%ebp,24(%%esp)\n\t"
        "call %P[allocate]\n\t"
        "add $8,%%esp\n\t"
        ".cfi_adjust_cfa_offset -8\n\t"
        "mov %%eax,%%esi\n\t"
        "mov %%esi,24(%%esp)\n\t"
        "mov %%esp,%%edx\n\t"
        "sub $96,%%esp\n\t"
        ".cfi_adjust_cfa_offset 96\n\t"
        "push %%esi\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push %%ebp\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push %%ebx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push %%edx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %P[capture]\n\t"
        "lea 112(%%esp),%%esp\n\t"
        ".cfi_adjust_cfa_offset -112\n\t"
        "mov 16(%%esp),%%ebp\n\t"
        "mov %%esp,%%edx\n\t"
        "lea -92(%%esp),%%ecx\n\t"
        "sub $96,%%esp\n\t"
        ".cfi_adjust_cfa_offset 96\n\t"
        "push %%esi\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push %%ebp\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push %%ebx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push %%edx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %P[reverse]\n\t"
        "mov 24(%%esp),%%ebx\n\t"
        "mov 28(%%esp),%%edi\n\t"
        "mov 32(%%esp),%%ebp\n\t"
        "mov 36(%%esp),%%esi\n\t"
        "lea 116(%%esp),%%esp\n\t"
        ".cfi_adjust_cfa_offset -116\n\t"
        "test %%ebx,%%ebx\n\t"
        "jle 7f\n\t"
        "mov 16(%%esp),%%eax\n\t"
        "mov 24(%%esp),%%ecx\n\t"
        "sub %%eax,%%ecx\n\t"
        "mov %%eax,44(%%esp)\n\t"
        "mov %%ecx,28(%%esp)\n\t"
        "mov %%ebx,20(%%esp)\n\t"
        "jmp 2f\n\t"
        "1: mov 28(%%esp),%%ecx\n\t"
        "mov 44(%%esp),%%eax\n\t"
        "mov 40(%%esp),%%edi\n\t"
        "2: mov %%esp,%%edx\n\t"
        "lea -92(%%esp),%%ebp\n\t"
        "sub $96,%%esp\n\t"
        ".cfi_adjust_cfa_offset 96\n\t"
        "push %%ecx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push %%edi\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push %%edx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push %%ebp\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %P[extract]\n\t"
        "mov 24(%%esp),%%esi\n\t"
        "mov 28(%%esp),%%ebp\n\t"
        "mov 32(%%esp),%%ebx\n\t"
        "mov 36(%%esp),%%edi\n\t"
        "lea 116(%%esp),%%esp\n\t"
        ".cfi_adjust_cfa_offset -116\n\t"
        "mov 40(%%esp),%%ecx\n\t"
        "push %%esi\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push %%ebp\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %P[write]\n\t"
        "mov 60(%%esp),%%ecx\n\t"
        "mov 36(%%esp),%%eax\n\t"
        "add $4,%%ecx\n\t"
        "add $16,%%esp\n\t"
        ".cfi_adjust_cfa_offset -16\n\t"
        "dec %%eax\n\t"
        "mov %%ecx,44(%%esp)\n\t"
        "mov %%eax,20(%%esp)\n\t"
        "jne 1b\n\t"
        "7: mov 24(%%esp),%%edx\n\t"
        "push %%edx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %P[release]\n\t"
        "mov 20(%%esp),%%eax\n\t"
        "push %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %P[release]\n\t"
        "add $8,%%esp\n\t"
        ".cfi_adjust_cfa_offset -8\n\t"
        "pop %%edi\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        ".cfi_restore 7\n\t"
        "pop %%esi\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        ".cfi_restore 6\n\t"
        "pop %%ebp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        ".cfi_restore 5\n\t"
        "9: .cfi_restore_state\n\t"
        "pop %%ebx\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        ".cfi_restore 3\n\t"
        "add $20,%%esp\n\t"
        ".cfi_adjust_cfa_offset -20\n\t"
        "ret\n\t"
        :: [allocate] "i"(&::nfs::memory::AllocateRuntimeStorage),
           [release] "i"(&::nfs::memory::runtime::ReleaseUnspecified), [capture] "i"(&CapturePairs),
           [reverse] "i"(&ReverseStream), [extract] "i"(&ExtractField),
           [write] "i"(&PackedBitFields::WriteRun) : "memory", "cc");
}
}  // namespace nfs::containers
