#include "game/array/element_lifetime.h"
#include "game/frontend/storage/owning_list.h"
#include "game/frontend/storage/fixed_cell_pools.h"

#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"


namespace nfs::frontend {

void FETrackCellBlock::ConstructCells() {
    ::nfs::array::ConstructElements(
        reinterpret_cast<void*>(reinterpret_cast<unsigned>(this) + 0xcu),
        0x34u, 0x20,
        CodeAddress<::nfs::array::ElementLifetimeCallback*>(0x005b3d60u),
        CodeAddress<::nfs::array::ElementLifetimeCallback*>(0x005bf190u));
}

void FETrackCellBlock::AppendFreeCell(unsigned address) {
    auto* const fields = static_cast<volatile FETrackCellBlock*>(this);
    FETrackCell* const tail = fields->lastFree;
    if (address == 0) {
        return;
    }
    auto* const cell = reinterpret_cast<volatile FETrackCell*>(address);
    if (tail != nullptr) {
        FETrackCell* const after = static_cast<volatile FETrackCell*>(tail)->next;
        cell->next = after;
        if (after != nullptr) {
            static_cast<volatile FETrackCell*>(after)->previous =
                const_cast<FETrackCell*>(cell);
        }
        cell->previous = tail;
        static_cast<volatile FETrackCell*>(tail)->next =
            const_cast<FETrackCell*>(cell);
    } else {
        FETrackCell* const head = fields->firstFree;
        cell->next = head;
        if (head != nullptr) {
            static_cast<volatile FETrackCell*>(head)->previous =
                const_cast<FETrackCell*>(cell);
        }
        cell->previous = nullptr;
        fields->firstFree = const_cast<FETrackCell*>(cell);
    }
    if (fields->lastFree == tail) {
        fields->lastFree = const_cast<FETrackCell*>(cell);
    }
    fields->freeCount = fields->freeCount + 1u;
}

void FETrackCellBlock::InitializeFreeList() {
    auto* const fields = static_cast<volatile FETrackCellBlock*>(this);
    fields->freeListTable = NFS_AT(rdata_008A2C14, 4);
    fields->firstFree = nullptr;
    fields->lastFree = nullptr;
    fields->freeCount = 0;
    fields->activeCount = 0;
    unsigned address = reinterpret_cast<unsigned>(this) + 0xcu;
    for (unsigned i = 0; i != 32; ++i, address += 0x34u) {
        AppendFreeCell(address);
    }
}

// Native 5C00A0: one base credit is armed before the vector constructor.
// The accepted vector constructor owns partial-array unwinding itself.
FETrackCellBlock* NFS_THISCALL FETrackCellBlock::Build(FETrackCellBlock* self) {
    struct Initialization {
        FETrackCellBlock* block;
        volatile bool baseArmed;
    } state{self, false};
    platform::RunWithRuntimeCleanup(
        +[](void* payload) {
            auto& state = *static_cast<Initialization*>(payload);
            auto* const fields = static_cast<volatile FETrackCellBlock*>(state.block);
            fields->next = reinterpret_cast<FETrackCellBlock*>(0xabadcafeu);
            fields->previous = reinterpret_cast<FETrackCellBlock*>(0xabadcafeu);
            state.baseArmed = true;
            fields->table = NFS_AT(rdata_008A2F30, 0xc);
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

void FEObjectCellBlock::ConstructCells() {
    ::nfs::array::ConstructElements(
        reinterpret_cast<void*>(reinterpret_cast<unsigned>(this) + 0xcu),
        0x18u, 0x40,
        reinterpret_cast<::nfs::array::ElementLifetimeCallback*>(&FEObjectCell::Initialize),
        reinterpret_cast<::nfs::array::ElementLifetimeCallback*>(&FEObjectCell::Destroy));
}

void FEObjectCellBlock::AppendFreeCell(unsigned address) {
    auto* const fields = static_cast<volatile FEObjectCellBlock*>(this);
    FEObjectCell* const tail = fields->lastFree;
    if (address == 0) {
        return;
    }
    auto* const cell = reinterpret_cast<volatile FEObjectCell*>(address);
    if (tail != nullptr) {
        FEObjectCell* const after = static_cast<volatile FEObjectCell*>(tail)->next;
        cell->next = after;
        if (after != nullptr) {
            static_cast<volatile FEObjectCell*>(after)->previous =
                const_cast<FEObjectCell*>(cell);
        }
        cell->previous = tail;
        static_cast<volatile FEObjectCell*>(tail)->next =
            const_cast<FEObjectCell*>(cell);
    } else {
        FEObjectCell* const head = fields->firstFree;
        cell->next = head;
        if (head != nullptr) {
            static_cast<volatile FEObjectCell*>(head)->previous =
                const_cast<FEObjectCell*>(cell);
        }
        cell->previous = nullptr;
        fields->firstFree = const_cast<FEObjectCell*>(cell);
    }
    if (fields->lastFree == tail) {
        fields->lastFree = const_cast<FEObjectCell*>(cell);
    }
    fields->freeCount = fields->freeCount + 1u;
}

void FEObjectCellBlock::InitializeFreeList() {
    auto* const fields = static_cast<volatile FEObjectCellBlock*>(this);
    fields->freeListTable = NFS_AT(rdata_008A2C14, 4);
    fields->firstFree = nullptr;
    fields->lastFree = nullptr;
    fields->freeCount = 0;
    fields->activeCount = 0;
    unsigned address = reinterpret_cast<unsigned>(this) + 0xcu;
    for (unsigned i = 0; i != 64; ++i, address += 0x18u) {
        AppendFreeCell(address);
    }
}

// Native 5C02B0: one base credit is armed before the vector constructor.
// The accepted vector constructor owns partial-array unwinding itself.
FEObjectCellBlock* NFS_THISCALL FEObjectCellBlock::Build(FEObjectCellBlock* self) {
    struct Initialization {
        FEObjectCellBlock* block;
        volatile bool baseArmed;
    } state{self, false};
    platform::RunWithRuntimeCleanup(
        +[](void* payload) {
            auto& state = *static_cast<Initialization*>(payload);
            auto* const fields = static_cast<volatile FEObjectCellBlock*>(state.block);
            fields->next = reinterpret_cast<FEObjectCellBlock*>(0xabadcafeu);
            fields->previous = reinterpret_cast<FEObjectCellBlock*>(0xabadcafeu);
            state.baseArmed = true;
            fields->table = NFS_AT(rdata_008A2F30, 0x10);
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
