#include "game/containers/record_range32.h"
#include "core/hook.h"

namespace nfs::containers {
__attribute__((naked, noipa))
void RecordRange32Entries::Sort([[maybe_unused]] void* first,
    [[maybe_unused]] void* last, [[maybe_unused]] int ideal) {
    asm volatile(
        ".cfi_def_cfa %%esp, 4\n\t"
        "leal 4(%%esp), %%eax\n\t"
        "pushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %c[target]\n\t"
        "addl $4, %%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "ret\n\t"
        : : [target] "i"(&RecordRange32::SortIncoming)
        : "eax", "ecx", "edx", "memory");
}
// This boundary forwards raw EAX; it does not define a semantic sort reply.
__attribute__((naked, noipa))
unsigned RecordRange32Entries::SortAll([[maybe_unused]] void* first,
    [[maybe_unused]] void* last) {
    asm volatile(
        ".cfi_def_cfa %%esp, 4\n\t"
        "movl 8(%%esp), %%eax\n\t"
        "movl 4(%%esp), %%ecx\n\t"
        "movl %%eax, %%edx\n\t"
        "subl %%ecx, %%edx\n\t"
        "sarl $5, %%edx\n\t"
        "pushl %%edx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "pushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %c[target]\n\t"
        "addl $12, %%esp\n\t"
        ".cfi_adjust_cfa_offset -12\n\t"
        "ret\n\t"
        : : [target] "i"(&RecordRange32Entries::Sort)
        : "eax", "ecx", "edx", "memory");
}
}  // namespace nfs::containers
NFS_BIND_CODE(0x00434ee0, nfs::containers::RecordRange32Entries::Sort);
NFS_DIAGNOSTIC_CODE(0x00434ee0, nfs::containers::RecordRange32Entries::Sort);
NFS_BIND_CODE(0x00437da0, nfs::containers::RecordRange32Entries::SortAll);
NFS_DIAGNOSTIC_CODE(0x00437da0, nfs::containers::RecordRange32Entries::SortAll);
