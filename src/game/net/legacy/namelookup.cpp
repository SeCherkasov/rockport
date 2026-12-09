#include "game/net/containers/network_name_lookup.h"
#include "game/net/containers/record_cell.h"

#include "core/hook.h"
#include "core/original.h"

namespace nfs::net {


namespace {

template <class T>
const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(static_cast<const unsigned char*>(base) + offset);
}

// The table stores a cdecl function pointer, not a virtual method.

}  // namespace

// 0x00852E60. A zero comparison result matches the name. The value at
// node + 0x04 is returned unchanged; consumers decide how to interpret it.
void* NetworkNameTable::FindName(const NetworkNameTable* table, const char* name) {
    const int bucket = NameBucket(table, name);
    Node* node = table->buckets[bucket];
    while (node != nullptr) {
        const char* const candidate = node->name;
        Comparator* const compare = table->compare;
        if (compare(candidate, name) == 0) {
            return reinterpret_cast<void*>(node->value);
        }
        node = node->next;
    }
    return nullptr;
}


// 0x00848200. The value in the record table is a cell, not the record itself.
void* NetworkNameLookup::FindRecord(const void* directory, const char* name) {
    const void* const table = At<void*>(directory, 0x8c8);
    if (table == nullptr || name == nullptr) {
        return nullptr;
    }

    const void* const found = NetworkNameTable::FindName(NetworkNameTable::Borrow(table), name);
    if (found == nullptr) {
        return nullptr;
    }

    return RecordCell::Read(RecordCell::Borrow(found));
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00852e60, nfs::net::NetworkNameTable::FindName);
NFS_DIAGNOSTIC_CODE(0x00852e60, nfs::net::NetworkNameTable::FindName);
NFS_BIND_CODE(0x00848200, nfs::net::NetworkNameLookup::FindRecord);
NFS_DIAGNOSTIC_CODE(0x00848200, nfs::net::NetworkNameLookup::FindRecord);
