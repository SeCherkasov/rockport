#include "game/net/containers/filtered_list.h"
#include "core/hook.h"

namespace nfs::net {
// 0x0083E120: cdecl3, full comparator EAX. Read right, left, then contexts.
int FilteredList::CompareIndexNodes(void* context, const void* left, const void* right) {
    const auto* const rightSlot = static_cast<Node* const volatile*>(right);
    void* const rightValue = static_cast<volatile Node*>(*rightSlot)->value;
    const auto* const leftSlot = static_cast<Node* const volatile*>(left);
    void* const leftValue = static_cast<volatile Node*>(*leftSlot)->value;
    auto* const list = static_cast<volatile FilteredList*>(static_cast<FilteredList*>(context));
    void* const second = list->sortContextB;
    void* const first = list->sortContextA;
    ValueCompare* const compare = list->sortCompare;
    return compare(first, second, leftValue, rightValue);
}
}
NFS_BIND_CODE(0x0083e120, nfs::net::FilteredList::CompareIndexNodes);
NFS_DIAGNOSTIC_CODE(0x0083e120, nfs::net::FilteredList::CompareIndexNodes);
