#include "game/frontend/scripts/fereflist.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::frontend {

// Native 5AD400 initializes only the table, two pointers and ownership byte.
FERefList* NFS_THISCALL FERefList::Initialize(FERefList* self) {
    auto* list = static_cast<volatile FERefList*>(self);
    list->table = NFS_AT(rdata_008A2C14, 0xc);
    list->head = nullptr;
    list->tail = nullptr;
    list->borrowed = 0;
    return self;
}

// Borrowed links name another list; an owned list answers with its own head.
void* NFS_THISCALL FERefList::ResolveHead(FERefList* self) {
    auto* list = static_cast<volatile FERefList*>(self);
    while (list->borrowed != 0) {
        list = static_cast<FERefList*>(list->head);
    }
    return list->head;
}

void NFS_THISCALL FERefList::SetBorrowed(FERefList* self, void* source) {
    auto* list = static_cast<volatile FERefList*>(self);
    if (source == nullptr) {
        list->head = nullptr;
        list->tail = nullptr;
        list->borrowed = 0;
        return;
    }
    // Native 5B8F92 keeps the incoming pointer outside its caller-visible slot.
    void* volatile heldSource = source;
    if (list->borrowed == 0) {
        Clear(self);
    }
    list->head = heldSource;
    list->borrowed = 1;
}

void NFS_THISCALL FERefList::Reset(FERefList* self) {
    auto* list = static_cast<volatile FERefList*>(self);
    const unsigned char heldOwnership = list->borrowed;
    list->table = NFS_AT(rdata_008A2C14, 0xc);
    if (heldOwnership == 0) {
        Clear(self);
    }
}

FERefList* FERefList::DeleteBorrowed(volatile unsigned& flags) {
    Reset(this);
    // Native 5B95D5 reads the original flag byte after Clear's callbacks.
    if ((*reinterpret_cast<volatile unsigned char*>(&flags) & 1u) != 0) {
        memory::runtime::Release(this);
    }
    return this;
}
}  // namespace nfs::frontend
