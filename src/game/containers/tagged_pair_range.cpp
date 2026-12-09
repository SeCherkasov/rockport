#include "game/containers/tagged_pair_range.h"

namespace nfs::containers {
namespace {
const TaggedPair& Record(unsigned address) { return *reinterpret_cast<const TaggedPair*>(address); }
TaggedPair& Target(unsigned address) { return *reinterpret_cast<TaggedPair*>(address); }
}  // namespace

unsigned TaggedPairRange::Locate(unsigned tag) const {
    unsigned cursor = first_;
    while (cursor != last_) {
        if (Record(cursor).tag == tag) break;
        cursor += 8u;
    }
    return cursor;
}

unsigned TaggedPairRange::CopyInto(unsigned destination, unsigned tag) const {
    unsigned cursor = first_;
    while (cursor != last_) {
        if (Record(cursor).tag != tag) {
            const unsigned value = Record(cursor).value;
            Target(destination).value = value;
            // Publication of value may alias the source tag: reread it afterwards.
            const unsigned copiedTag = Record(cursor).tag;
            Target(destination).tag = copiedTag;
            destination += 8u;
        }
        cursor += 8u;
    }
    return destination;
}

__attribute__((noipa, force_align_arg_pointer))
unsigned TaggedPairRange::Compact(unsigned first, unsigned last, unsigned destination,
                                  unsigned tag) {
    return TaggedPairRange(first, last).CopyInto(destination, tag);
}
__attribute__((noipa, force_align_arg_pointer))
unsigned TaggedPairRange::LocateFirst(unsigned first, unsigned last, unsigned tag) {
    return TaggedPairRange(first, last).Locate(tag);
}
__attribute__((noipa, force_align_arg_pointer))
unsigned TaggedPairRange::FindValue(unsigned first, unsigned last, unsigned tag) {
    const unsigned cursor = TaggedPairRange(first, last).Locate(tag);
    return cursor == last ? 0u : Record(cursor).value;
}

// Keep actual saved cells: output may alias them or the late incoming output cell.
__attribute__((naked, noipa))
unsigned TaggedPairRange::CopyExceptTag(unsigned, unsigned, unsigned, unsigned, unsigned) {
    asm volatile(
        "mov 8(%%esp),%%eax\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\t"
        "mov 16(%%esp),%%esi\n\tcmp %%esi,%%eax\n\tje 2f\n\t"
        ".cfi_remember_state\n\t"
        "mov 20(%%esp),%%edx\n\t"
        "push %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 3,-12\n\t"
        "push %%edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 7,-16\n\t"
        "mov 32(%%esp),%%edi\n\t"
        "sub $48,%%esp\n\t.cfi_adjust_cfa_offset 48\n\t"
        "push %%edi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[compact]\n\t"
        "mov %%eax,%%edx\n\tlea 64(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -64\n\t"
        "mov 16(%%esp),%%eax\n\t"
        "pop %%edi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 7\n\t"
        "pop %%ebx\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 3\n\t"
        "mov %%edx,(%%eax)\n\t"
        "pop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\tret\n\t"
        "2: .cfi_restore_state\n\t"
        "mov 8(%%esp),%%eax\n\tmov 20(%%esp),%%ecx\n\tmov %%ecx,(%%eax)\n\t"
        "pop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\tret"
        :: [compact] "i"(&Compact) : "memory", "cc");
}

// The nested five-word packet is an actual outgoing packet, not copied inputs.
__attribute__((naked, noipa))
unsigned TaggedPairRange::RemoveTag(unsigned, unsigned, unsigned, unsigned) {
    asm volatile(
        "mov 8(%%esp),%%ecx\n\tmov 12(%%esp),%%eax\n\tcmp %%eax,%%ecx\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\tje 2f\n\t"
        "mov 20(%%esp),%%esi\n\t"
        "sub $48,%%esp\n\t.cfi_adjust_cfa_offset 48\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[locate]\n\t"
        "mov 4(%%esp),%%edx\n\tlea 60(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -60\n\t"
        "mov %%eax,%%ecx\n\tmov %%edx,%%eax\n\tcmp %%eax,%%ecx\n\tje 2f\n\t"
        ".cfi_remember_state\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "mov 12(%%esp),%%esi\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "lea 8(%%ecx),%%edx\n\tpush %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[copy]\n\t"
        "add $20,%%esp\n\t.cfi_adjust_cfa_offset -20\n\tmov %%esi,%%eax\n\t"
        "pop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\tret\n\t"
        "2: .cfi_restore_state\n\t"
        "mov 8(%%esp),%%eax\n\tmov %%ecx,(%%eax)\n\t"
        "pop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\tret"
        :: [locate] "i"(&LocateFirst), [copy] "i"(&CopyExceptTag) : "memory", "cc");
}

// The storage's +8 end and +4 first are snapshots before the conditional S4 read.
__attribute__((naked, noipa))
unsigned NFS_THISCALL TaggedPairRange::FindByTag(const void*, unsigned) {
    asm volatile(
        "mov 8(%%ecx),%%edx\n\tmov 4(%%ecx),%%eax\n\tcmp %%edx,%%eax\n\tje 1f\n\t"
        ".cfi_remember_state\n\t"
        "mov 4(%%esp),%%ecx\n\tsub $48,%%esp\n\t.cfi_adjust_cfa_offset 48\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[find]\n\t"
        "lea 60(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -60\n\tret $4\n\t"
        "1: .cfi_restore_state\n\txor %%eax,%%eax\n\tret $4"
        :: [find] "i"(&FindValue) : "memory", "cc");
}
}  // namespace nfs::containers
