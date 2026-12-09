#include "game/containers/record_range32.h"
#include "core/hook.h"

namespace nfs::containers {
__attribute__((naked, noipa))
void RecordRange32Entries::SamplePivot([[maybe_unused]] void* first,
    [[maybe_unused]] void* middle, [[maybe_unused]] void* last) {
    // Median sampling publishes into and later rereads the original cells.
    asm volatile(
        ".cfi_def_cfa %%esp, 4\n\t"
        "leal 4(%%esp), %%eax\n\t"
        "pushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %c[operation]\n\t"
        "addl $4, %%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "ret\n\t"
        : : [operation] "i"(&RecordRange32::SamplePivotIncoming)
        : "eax", "ecx", "edx", "memory");
}
}  // namespace nfs::containers

NFS_BIND_CODE(0x00425f20, nfs::containers::RecordRange32Entries::SamplePivot);
NFS_DIAGNOSTIC_CODE(0x00425f20, nfs::containers::RecordRange32Entries::SamplePivot);
NFS_BIND_CODE(0x004305d0, nfs::containers::RecordRange32::InsertionSort);
NFS_DIAGNOSTIC_CODE(0x004305d0, nfs::containers::RecordRange32::InsertionSort);
