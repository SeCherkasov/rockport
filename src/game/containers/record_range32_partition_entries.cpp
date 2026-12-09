#include "game/containers/record_range32.h"
#include "core/hook.h"

namespace nfs::containers {
__attribute__((naked, noipa))
RecordPartition32* RecordRange32Entries::Partition([[maybe_unused]] void* result,
    [[maybe_unused]] void* first, [[maybe_unused]] void* last) {
    // Keep the native hidden reply and range words as borrowed original cells.
    asm volatile(
        ".cfi_def_cfa %%esp, 4\n\t"
        "leal 4(%%esp), %%eax\n\t"
        "pushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %c[operation]\n\t"
        "addl $4, %%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "ret\n\t"
        : : [operation] "i"(&RecordRange32::PartitionIncoming)
        : "eax", "ecx", "edx", "memory");
}
}  // namespace nfs::containers

NFS_BIND_CODE(0x0042da90, nfs::containers::RecordRange32Entries::Partition);
NFS_DIAGNOSTIC_CODE(0x0042da90, nfs::containers::RecordRange32Entries::Partition);
