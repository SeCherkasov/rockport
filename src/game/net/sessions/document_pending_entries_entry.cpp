#include "game/net/sessions/document_pending_entries.h"
#include "core/hook.h"

namespace nfs::net {
extern "C" int DocumentPendingEntriesSelect(DocumentPendingEntries*,
                                            const volatile int*,
                                            unsigned* const volatile*);

// Keep actual S8/S12 available to the ordinary aligned C++ search.
// Private saved-register homes and caller-saved residue are not replicated.
__attribute__((naked)) int DocumentPendingEntries::SelectSmallest(
    DocumentPendingEntries*, int, unsigned*) {
    asm volatile(
        "leal 12(%%esp), %%eax\n\t"
        "pushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "leal 12(%%esp), %%eax\n\t"
        "pushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "pushl 12(%%esp)\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\t"
        "addl $12, %%esp\n\t"
        ".cfi_adjust_cfa_offset -12\n\t"
        "ret\n\t"
        : : "i"(&DocumentPendingEntriesSelect) : "memory");
}
}

NFS_BIND_CODE(0x00836d40, nfs::net::DocumentPendingEntries::SelectSmallest);
NFS_DIAGNOSTIC_CODE(0x00836d40, nfs::net::DocumentPendingEntries::SelectSmallest);
