#include "game/frontend/scripts/fereflist.h"

namespace nfs::frontend {
namespace {
typedef void* Pointer __attribute__((may_alias));
using Word = unsigned __attribute__((may_alias));

template<class T>
volatile T& Field(void* node, unsigned offset) {
    return *reinterpret_cast<volatile T*>(
        static_cast<unsigned char*>(node) + offset);
}

void* FirstNode(FERefList* self) {
    auto* list = static_cast<volatile FERefList*>(self);
    if (list->borrowed != 0) {
        return FERefList::ResolveHead(static_cast<FERefList*>(list->head));
    }
    return list->head;
}
}  // namespace

void* NFS_THISCALL FERefList::BorrowedSource(FERefList* self) {
    auto* list = static_cast<volatile FERefList*>(self);
    if (list->borrowed == 0) {
        return nullptr;
    }
    return list->head;
}

bool NFS_THISCALL FERefList::Contains(FERefList* self, void* wanted) {
    void* node = FirstNode(self);
    while (node != nullptr) {
        if (node == wanted) {
            return true;
        }
        node = Field<Pointer>(node, 4);
    }
    return false;
}

int NFS_THISCALL FERefList::IndexOf(FERefList* self, void* wanted) {
    void* node = FirstNode(self);
    unsigned index = 0;
    while (node != nullptr) {
        if (node == wanted) {
            int result;
            __builtin_memcpy(&result, &index, sizeof(result));
            return result;
        }
        node = Field<Pointer>(node, 4);
        ++index;
    }
    return -1;
}

// Native 5B26E0 reloads neighbours after publishing each earlier store.
void* NFS_THISCALL FERefList::Unlink(FERefList* self, void* node) {
    if (node == nullptr) {
        return nullptr;
    }
    auto* list = static_cast<volatile FERefList*>(self);
    if (node == list->head) {
        list->head = Field<Pointer>(node, 4);
    }
    if (node == list->tail) {
        list->tail = Field<Pointer>(node, 8);
    }
    void* const previous = Field<Pointer>(node, 8);
    if (previous != nullptr) {
        Field<Pointer>(previous, 4) = Field<Pointer>(node, 4);
    }
    void* const next = Field<Pointer>(node, 4);
    if (next != nullptr) {
        Field<Pointer>(next, 8) = Field<Pointer>(node, 8);
    }
    Field<Word>(node, 4) = 0xabadcafeu;
    Field<Word>(node, 8) = 0xabadcafeu;
    return node;
}

void* NFS_THISCALL FERefList::PopHead(FERefList* self) {
    void* const held = static_cast<volatile FERefList*>(self)->head;
    if (held != nullptr) {
        Unlink(self, held);
    }
    return held;
}

void* NFS_THISCALL FERefList::PopTail(FERefList* self) {
    void* const held = static_cast<volatile FERefList*>(self)->tail;
    if (held != nullptr) {
        Unlink(self, held);
    }
    return held;
}

void* NFS_THISCALL FERefList::NodeAt(FERefList* self, unsigned depth) {
    void* node = FirstNode(self);
    unsigned index = 0;
    while (node != nullptr && index < depth) {
        node = Field<Pointer>(node, 4);
        ++index;
    }
    return node;
}

unsigned NFS_THISCALL FERefList::Count(FERefList* self) {
    void* node = FirstNode(self);
    unsigned count = 0;
    while (node != nullptr) {
        node = Field<Pointer>(node, 4);
        ++count;
    }
    return count;
}
}  // namespace nfs::frontend
