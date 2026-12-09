#include "game/net/containers/network_name_lookup.h"
#include "core/hook.h"

namespace nfs::net {
// 0x00852E10: cdecl3; the old value precedes the late value-cell read.
void* NetworkNameTable::ReplaceNameBorrowed(const volatile unsigned* cells) {
    auto* const table = reinterpret_cast<NetworkNameTable*>(cells[0]);
    const char* const name = reinterpret_cast<const char*>(cells[1]);
    const int bucket = NameBucket(table, name);
    Node* node = table->buckets[bucket];
    while (node != nullptr) {
        const char* const candidate = node->name;
        Comparator* const compare = table->compare;
        if (compare(candidate, name) == 0) {
            const unsigned previous = node->value;
            const unsigned value = cells[2];
            node->value = value;
            return reinterpret_cast<void*>(previous);
        }
        node = node->next;
    }
    return nullptr;
}
void* NetworkNameTable::ReplaceName([[maybe_unused]] NetworkNameTable* table,
        [[maybe_unused]] const char* name, [[maybe_unused]] void* value) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: [body] "i" (&NetworkNameTable::ReplaceNameBorrowed) : "memory", "cc");
}
}
NFS_BIND_CODE(0x00852e10, nfs::net::NetworkNameTable::ReplaceName);
NFS_DIAGNOSTIC_CODE(0x00852e10, nfs::net::NetworkNameTable::ReplaceName);
