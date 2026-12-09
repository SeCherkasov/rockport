#include "game/attrib/database/database.h"

#include "game/containers/vector_storage.h"

namespace nfs::attrib {

ListNode* List::CreateSentinel() {
    auto* const node = static_cast<ListNode*>(
        memory::PoolAlloc(sizeof(ListNode), memory::kStlTag));
    if (node != nullptr) {
        node->next = node;
    }
    node->prev = node;
    return node;
}

List* List::Initialize() {
    head = CreateSentinel();
    size = 0;
    return this;
}

void List::Clear() {
    ListNode* const sentinel = head;
    ListNode* node = sentinel->next;
    sentinel->next = sentinel;
    head->prev = head;
    size = 0;
    while (node != head) {
        ListNode* const next = node->next;
        memory::PoolFree(node, sizeof(ListNode), memory::kStlTag);
        node = next;
    }
}

void List::Release() {
    Clear();
    ListNode* const sentinel = head;
    if (sentinel != nullptr) {
        memory::PoolFree(sentinel, sizeof(ListNode), memory::kStlTag);
    }
    head = nullptr;
}

void Vector::Release() {
    // The descriptor vector owns its buffer, never the map's descriptors.
    reinterpret_cast<containers::VectorStorage*>(&first)->Release(2, memory::kStlTag);
}

void IndexTable::ReleaseEntries() {
    if ((static_cast<unsigned char>(max_probe) & 1u) == 0) {
        memory::Free(entries, bucket_count * sizeof(IndexEntry), nullptr);
        entries = nullptr;
        bucket_count = 0;
    }
    const unsigned retained = max_probe & 1u;
    count = 0;
    max_probe = retained;
}

}  // namespace nfs::attrib
