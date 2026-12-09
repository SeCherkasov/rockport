#include "game/frontend/scripts/fereflist.h"

namespace nfs::frontend {
namespace {
typedef void* Pointer __attribute__((may_alias));

volatile Pointer& Link(void* node, unsigned offset) {
    return *reinterpret_cast<volatile Pointer*>(
        static_cast<unsigned char*>(node) + offset);
}

// The tail comparison is fresh: aliased link stores can change the list itself.
__attribute__((always_inline)) inline void SpliceAfter(
    volatile FERefList* list, void* position, void* node) {
    if (position != nullptr) {
        void* const next = Link(position, 4);
        Link(node, 4) = next;
        if (next != nullptr) {
            Link(next, 8) = node;
        }
        Link(node, 8) = position;
        Link(position, 4) = node;
    } else {
        void* const first = list->head;
        Link(node, 4) = first;
        if (first != nullptr) {
            Link(first, 8) = node;
        }
        Link(node, 8) = nullptr;
        list->head = node;
    }
    if (list->tail == position) {
        list->tail = node;
    }
}
}  // namespace

void* NFS_THISCALL FERefList::InsertAfter(FERefList* self, void* position,
                                        void* node) {
    if (node != nullptr) {
        SpliceAfter(static_cast<volatile FERefList*>(self), position, node);
    }
    return node;
}

void* NFS_THISCALL FERefList::PushFront(FERefList* self, void* node) {
    if (node != nullptr) {
        auto* const list = static_cast<volatile FERefList*>(self);
        void* const first = list->head;
        Link(node, 4) = first;
        if (first != nullptr) {
            Link(first, 8) = node;
        }
        Link(node, 8) = nullptr;
        // Native 5B3C6C holds the tail before publishing the new head.
        void* const heldTail = list->tail;
        list->head = node;
        if (heldTail == nullptr) {
            list->tail = node;
        }
    }
    return node;
}

void* NFS_THISCALL FERefList::PushBack(FERefList* self, void* node) {
    auto* const list = static_cast<volatile FERefList*>(self);
    // Native 5B3C87 reads this even when the node is null.
    void* const heldTail = list->tail;
    if (node != nullptr) {
        SpliceAfter(list, heldTail, node);
    }
    return node;
}
}  // namespace nfs::frontend
