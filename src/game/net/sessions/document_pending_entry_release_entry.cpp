#include "game/net/sessions/document_pending_entries.h"
#include "core/hook.h"

namespace nfs::net {
extern "C" void DocumentPendingEntriesPurge(DocumentPendingEntries*, const volatile int*);

// Only the actual public flag cell is borrowed; no native private homes are copied.
__attribute__((naked)) void DocumentPendingEntries::Purge(DocumentPendingEntries*, int) {
    asm volatile(
        "leal 8(%%esp), %%eax\n\t"
        "pushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "pushl 8(%%esp)\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\t"
        "addl $8, %%esp\n\t"
        ".cfi_adjust_cfa_offset -8\n\t"
        "ret\n\t"
        : : "i"(&DocumentPendingEntriesPurge) : "memory");
}
}
NFS_BIND_CODE(0x008375e0, nfs::net::DocumentPendingEntries::Purge);
NFS_DIAGNOSTIC_CODE(0x008375e0, nfs::net::DocumentPendingEntries::Purge);
