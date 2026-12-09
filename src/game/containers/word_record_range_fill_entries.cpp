#include "game/containers/word_record_range.h"
#include "core/hook.h"

namespace nfs::containers {
#define NFS_RECORD_FILL_FRONT(words) \
    asm volatile( \
        ".cfi_def_cfa %%esp, 4\n\t" \
        "leal 4(%%esp), %%eax\n\t" \
        "pushl %%eax\n\t" \
        ".cfi_adjust_cfa_offset 4\n\t" \
        "call %c[target]\n\t" \
        "addl $4, %%esp\n\t" \
        ".cfi_adjust_cfa_offset -4\n\t" \
        "ret\n\t" \
        : : [target] "i"(&WordRecordRange<words>::FillIncoming) \
        : "eax", "ecx", "edx", "memory")

__attribute__((naked, noipa))
unsigned char* WordRecordRangeEntries::Fill7([[maybe_unused]] void* first,
    [[maybe_unused]] void* last, [[maybe_unused]] const void* value) {
    NFS_RECORD_FILL_FRONT(7);
}
__attribute__((naked, noipa))
unsigned char* WordRecordRangeEntries::Fill8([[maybe_unused]] void* first,
    [[maybe_unused]] void* last, [[maybe_unused]] const void* value) {
    NFS_RECORD_FILL_FRONT(8);
}
#undef NFS_RECORD_FILL_FRONT
}  // namespace nfs::containers
NFS_BIND_CODE(0x0041d520, nfs::containers::WordRecordRangeEntries::Fill8);
NFS_DIAGNOSTIC_CODE(0x0041d520, nfs::containers::WordRecordRangeEntries::Fill8);
NFS_BIND_CODE(0x0041d620, nfs::containers::WordRecordRangeEntries::Fill7);
NFS_DIAGNOSTIC_CODE(0x0041d620, nfs::containers::WordRecordRangeEntries::Fill7);
