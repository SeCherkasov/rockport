#include "game/array/element_lifetime.h"
#include "game/frontend/storage/owning_list.h"
#include "game/frontend/storage/fixed_cell_pools.h"

#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"


namespace nfs::frontend {

void FEFixedCellBlock::ConstructCells() {
    ::nfs::array::ConstructElements(
        reinterpret_cast<void*>(reinterpret_cast<unsigned>(this) + 0xcu),
        0x20u, 0x100,
        CodeAddress<::nfs::array::ElementLifetimeCallback*>(0x005ad540u),
        &FEOwningListNode::RestoreFixedCellDispatchStorage);
}

void FEFixedCellBlock::AppendFreeCell(unsigned address) {
    auto* const fields = static_cast<volatile FEFixedCellBlock*>(this);
    FEFixedCell* const tail = fields->lastFree;
    if (address == 0) {
        return;
    }
    auto* const cell = reinterpret_cast<volatile FEFixedCell*>(address);
    if (tail != nullptr) {
        FEFixedCell* const after = static_cast<volatile FEFixedCell*>(tail)->next;
        cell->next = after;
        if (after != nullptr) {
            static_cast<volatile FEFixedCell*>(after)->previous =
                const_cast<FEFixedCell*>(cell);
        }
        cell->previous = tail;
        static_cast<volatile FEFixedCell*>(tail)->next =
            const_cast<FEFixedCell*>(cell);
    } else {
        FEFixedCell* const head = fields->firstFree;
        cell->next = head;
        if (head != nullptr) {
            static_cast<volatile FEFixedCell*>(head)->previous =
                const_cast<FEFixedCell*>(cell);
        }
        cell->previous = nullptr;
        fields->firstFree = const_cast<FEFixedCell*>(cell);
    }
    if (fields->lastFree == tail) {
        fields->lastFree = const_cast<FEFixedCell*>(cell);
    }
    fields->freeCount = fields->freeCount + 1u;
}

void FEFixedCellBlock::InitializeFreeList() {
    auto* const fields = static_cast<volatile FEFixedCellBlock*>(this);
    fields->freeListTable = NFS_AT(rdata_008A2C14, 4);
    fields->firstFree = nullptr;
    fields->lastFree = nullptr;
    fields->freeCount = 0;
    fields->activeCount = 0;
    unsigned address = reinterpret_cast<unsigned>(this) + 0xcu;
    for (unsigned i = 0; i != 256; ++i, address += 0x20u) {
        AppendFreeCell(address);
    }
}

// Native 5BD710: one base credit is armed before the vector constructor.
// The accepted vector constructor owns partial-array unwinding itself.
FEFixedCellBlock* NFS_THISCALL FEFixedCellBlock::Build(FEFixedCellBlock* self) {
    struct Initialization {
        FEFixedCellBlock* block;
        volatile bool baseArmed;
    } state{self, false};
    platform::RunWithRuntimeCleanup(
        +[](void* payload) {
            auto& state = *static_cast<Initialization*>(payload);
            auto* const fields = static_cast<volatile FEFixedCellBlock*>(state.block);
            fields->next = reinterpret_cast<FEFixedCellBlock*>(0xabadcafeu);
            fields->previous = reinterpret_cast<FEFixedCellBlock*>(0xabadcafeu);
            state.baseArmed = true;
            fields->table = NFS_AT(rdata_008A2DEC, 0x2c);
            state.block->ConstructCells();
            state.block->InitializeFreeList();
            state.baseArmed = false;
        },
        +[](void* payload) {
            auto& state = *static_cast<Initialization*>(payload);
            if (state.baseArmed) {
                state.baseArmed = false;
                FEOwningListNode::RestoreBaseDispatchStorage(state.block);
            }
        }, &state);
    return self;
}

}  // namespace nfs::frontend
