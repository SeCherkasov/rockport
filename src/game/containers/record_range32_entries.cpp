#include "game/containers/record_range32.h"
#include "core/hook.h"

namespace nfs::containers {
__attribute__((naked, noipa))
void RecordRange32Entries::OrderThree([[maybe_unused]] void* first,
    [[maybe_unused]] void* middle, [[maybe_unused]] void* last) {
    // Preserve the original incoming words across aliasing record moves.
    asm volatile(
        ".cfi_def_cfa %%esp, 4\n\t"
        "leal 4(%%esp), %%eax\n\t"
        "pushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %c[operation]\n\t"
        "addl $4, %%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "ret\n\t"
        : : [operation] "i"(&RecordRange32::OrderThreeIncoming)
        : "eax", "ecx", "edx", "memory");
}
__attribute__((naked, noipa))
void RecordRange32Entries::Rotate([[maybe_unused]] void* first,
    [[maybe_unused]] void* middle, [[maybe_unused]] void* last) {
    // Preserve the original incoming words across aliasing record moves.
    asm volatile(
        ".cfi_def_cfa %%esp, 4\n\t"
        "leal 4(%%esp), %%eax\n\t"
        "pushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %c[operation]\n\t"
        "addl $4, %%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "ret\n\t"
        : : [operation] "i"(&RecordRange32::RotateIncoming)
        : "eax", "ecx", "edx", "memory");
}
}  // namespace nfs::containers

NFS_BIND_CODE(0x0041e710, nfs::containers::RecordRange32Entries::OrderThree);
NFS_DIAGNOSTIC_CODE(0x0041e710, nfs::containers::RecordRange32Entries::OrderThree);
NFS_BIND_CODE(0x0041e920, nfs::containers::RecordRange32Entries::Rotate);
NFS_DIAGNOSTIC_CODE(0x0041e920, nfs::containers::RecordRange32Entries::Rotate);
