#include "game/frontend/scripts/fereflist.h"

namespace nfs::frontend {

namespace {
template<class T>
volatile T& At(void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(
        static_cast<unsigned char*>(base) + offset);
}

using Dispose = void NFS_THISCALL(void*, int);
constexpr unsigned kPoison = 0xabadcafeu;
}

void* FERefList::DetachFreshHead() {
    auto* const list = static_cast<volatile FERefList*>(this);
    void* const node = list->head;
    if (node != nullptr) {
        list->head = At<void*>(node, 4);
        if (node == list->tail) {
            list->tail = At<void*>(node, 8);
        }
        void* const previous = At<void*>(node, 8);
        if (previous != nullptr) {
            At<void*>(previous, 4) = At<void*>(node, 4);
        }
        void* const next = At<void*>(node, 4);
        if (next != nullptr) {
            At<void*>(next, 8) = At<void*>(node, 8);
        }
        At<unsigned>(node, 4) = kPoison;
        At<unsigned>(node, 8) = kPoison;
    }
    return node;
}

// 5B3CD0: unlink the held first node, then reload the head after each callback.
void NFS_THISCALL FERefList::Clear(FERefList* self) {
    void* node = static_cast<volatile FERefList*>(self)->head;
    if (node != nullptr) {
        FERefList::Unlink(self, node);
    }
    while (node != nullptr) {
        auto** const table = *reinterpret_cast<Dispose***>(node);
        table[0](node, 1);
        node = self->DetachFreshHead();
    }
}

void FERefList::AppendCopy(void* key) {
    auto* const list = static_cast<volatile FERefList*>(this);
    void* const heldTail = list->tail;
    if (heldTail != nullptr) {
        void* const after = At<void*>(heldTail, 4);
        At<void*>(key, 4) = after;
        if (after != nullptr) {
            At<void*>(after, 8) = key;
        }
        At<void*>(key, 8) = heldTail;
        At<void*>(heldTail, 4) = key;
    } else {
        void* const first = list->head;
        At<void*>(key, 4) = first;
        if (first != nullptr) {
            At<void*>(first, 8) = key;
        }
        At<void*>(key, 8) = nullptr;
        list->head = key;
    }
    if (list->tail == heldTail) {
        list->tail = key;
    }
}

}  // namespace nfs::frontend
