#include "game/net/containers/network_name_lookup.h"
#include "core/hook.h"

namespace nfs::net {
// 0x00852EB0: cdecl2; full node value after unlink/cursor/freelist updates.
void* NetworkNameTable::RemoveName(NetworkNameTable* table, const char* name) {
    const int bucket = NameBucket(table, name);
    Node* volatile* slot = table->buckets + bucket;
    Node* node = *slot;
    for (;;) {
        if (node == nullptr) return nullptr;
        const char* const candidate = (*slot)->name;
        Comparator* const compare = table->compare;
        if (compare(candidate, name) == 0) break;
        slot = &(*slot)->next;
        node = *slot;
    }
    *slot = node->next;
    if (table->iteratorNode == node) table->iteratorNode = node->next;
    node->next = table->freeList;
    const unsigned count = table->liveCount - 1u;
    table->freeList = node;
    table->liveCount = count;
    return reinterpret_cast<void*>(node->value);
}
}
NFS_BIND_CODE(0x00852eb0, nfs::net::NetworkNameTable::RemoveName);
NFS_DIAGNOSTIC_CODE(0x00852eb0, nfs::net::NetworkNameTable::RemoveName);
