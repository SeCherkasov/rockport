#include "game/frontend/storage/multi_pool.h"
#include "game/memory/runtime_memory.h"

#include "core/opaque.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::frontend {

FESlotPool* FEMultiPool::FindStridePool(unsigned size) {
    FESlotPool* pool = static_cast<volatile FEMultiPool*>(this)->firstPool;
    while (pool != nullptr) {
        auto* const fields = static_cast<volatile FESlotPool*>(pool);
        if (fields->slotStride == size) {
            break;
        }
        pool = fields->next;
    }
    return pool;
}

FESlotPool* FEMultiPool::CreateStridePool(unsigned size) {
    auto* const pool = static_cast<FESlotPool*>(
        ::nfs::memory::runtime::Allocate(0x20));
    if (pool != nullptr) {
        auto* const fields = static_cast<volatile FESlotPool*>(pool);
        fields->next = reinterpret_cast<FESlotPool*>(0xabadcafeu);
        fields->previous = reinterpret_cast<FESlotPool*>(0xabadcafeu);
        fields->table = NFS_AT(rdata_008A2DEC);
        fields->blockListTable = NFS_AT(rdata_008A2C14, 4);
        fields->firstBlock = nullptr;
        fields->lastBlock = nullptr;
        fields->blockCount = 0;
        fields->slotStride = size;
    }
    return pool;
}

void FEMultiPool::LinkPool(FESlotPool* pool) {
    auto* const list = static_cast<volatile FEMultiPool*>(this);
    auto* const fields = static_cast<volatile FESlotPool*>(pool);
    FESlotPool* const head = list->firstPool;
    fields->next = head;
    if (head != nullptr) {
        static_cast<volatile FESlotPool*>(head)->previous = pool;
    }
    fields->previous = nullptr;
    const bool empty = list->lastPool == nullptr;
    list->firstPool = pool;
    if (empty) {
        list->lastPool = pool;
    }
    list->poolCount = list->poolCount + 1u;
}

// Native 0x005BCB70: one held size word, full pointer, RET 4; no EH frame.
void* NFS_THISCALL FEMultiPool::AllocateHeld(FEMultiPool* self, unsigned size) {
    if (size == 0) {
        return nullptr;
    }
    FESlotPool* pool = self->FindStridePool(size);
    if (pool == nullptr) {
        pool = CreateStridePool(size);
        if (pool != nullptr) {
            self->LinkPool(pool);
        }
    }
    // Allocation failure still forwards the null pool in the original.
    return FESlotPool::Allocate(pool);
}

void FEMultiPool::ReleaseEmptyPool(FESlotPool* pool) {
    using RemoveNode = void NFS_THISCALL(FEMultiPool*, FESlotPool*);
    CodeAt<RemoveNode>(0x005aef40u)(this, pool);
    using DeletePool = void NFS_THISCALL(FESlotPool*, unsigned);
    const unsigned table = static_cast<volatile FESlotPool*>(pool)->table;
    auto* const target = *reinterpret_cast<DeletePool* const volatile*>(table);
    target(pool, 1);
}

// Native 0x005B2B60: one held slot word, no meaningful EAX contract, RET 4.
void NFS_THISCALL FEMultiPool::ReleaseHeld(FEMultiPool* self, void* slot) {
    if (slot == nullptr) {
        return;
    }
    FESlotPool* pool = static_cast<volatile FEMultiPool*>(self)->firstPool;
    while (pool != nullptr) {
        if (FESlotPool::Release(pool, slot)) {
            break;
        }
        pool = static_cast<volatile FESlotPool*>(pool)->next;
    }
    // Native also reads the null receiver when no pool accepted the slot.
    pool = Opaque(pool);
    if (static_cast<volatile FESlotPool*>(pool)->blockCount != 0) {
        return;
    }
    self->ReleaseEmptyPool(pool);
}

}  // namespace nfs::frontend
