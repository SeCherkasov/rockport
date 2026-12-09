#include "game/net/parameters/network_text_storage.h"
#include "game/memory/allocation/heap.h"
#include "game/memory/allocation/network_heap.h"
#include "core/hook.h"

namespace nfs::net {

unsigned NetworkTextStorage::ReplaceIncoming(volatile unsigned* cells) {
    auto* const slot = reinterpret_cast<char* volatile*>(cells[0]);
    char* const previous = *slot;
    if (previous != nullptr) ::nfs::memory::HeapFree(previous);
    // Free may replace this original incoming word before it is captured.
    const auto* source = reinterpret_cast<const volatile unsigned char*>(cells[1]);
    const auto* scan = source;
    unsigned length = 0;
    while (*scan != 0) {
        ++scan;
        ++length;
    }
    auto* const allocation = static_cast<unsigned char*>(
        ::nfs::memory::AllocateNetworkBlock(length + 1u));
    *slot = reinterpret_cast<char*>(allocation);
    auto* destination = static_cast<volatile unsigned char*>(allocation);
    for (;;) {
        const unsigned char current = *source++;
        *destination++ = current;
        if (current == 0) break;
    }
    // The native byte loop overwrites only AL, whose final byte is NUL.
    return reinterpret_cast<unsigned>(allocation) & 0xffffff00u;
}

unsigned NetworkTextStorage::Replace(char**, const char*) {
    asm volatile("lea 4(%%esp),%%eax\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\tlea 4(%%esp),%%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\tret"
        :: [body] "i" (&ReplaceIncoming) : "eax", "ecx", "edx", "memory", "cc");
}

} // namespace nfs::net

NFS_BIND_CODE(0x0083eb30, nfs::net::NetworkTextStorage::Replace);
NFS_DIAGNOSTIC_CODE(0x0083eb30, nfs::net::NetworkTextStorage::Replace);
