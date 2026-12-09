#include "game/array/element_lifetime.h"
#include "game/frontend/storage/owning_list.h"
#include "game/frontend/storage/fixed_cell_pools.h"

#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"


namespace nfs::frontend {

FEObjectCell* NFS_THISCALL FEObjectCell::Initialize(FEObjectCell* self) {
    auto* const fields = static_cast<volatile FEObjectCell*>(self);
    fields->next = reinterpret_cast<FEObjectCell*>(0xabadcafeu);
    fields->previous = reinterpret_cast<FEObjectCell*>(0xabadcafeu);
    fields->table = NFS_AT(rdata_008A2C14, 0x14);
    fields->unknown_0c = 0;
    fields->unknown_10 = 0;
    fields->records = nullptr;
    return self;
}

// Native 5BE440 owns one base-table credit while destroying the record array.
// The vector destructor owns its element cleanup; the cookie block is released
// only after that call returns normally.
void NFS_THISCALL FEObjectCell::Destroy(FEObjectCell* self) {
    struct Destruction {
        FEObjectCell* cell;
        volatile bool baseArmed;
    } state{self, false};
    platform::RunWithRuntimeCleanup(
        +[](void* payload) {
            auto& state = *static_cast<Destruction*>(payload);
            auto* const fields = static_cast<volatile FEObjectCell*>(state.cell);
            fields->table = NFS_AT(rdata_008A2C14, 0x14);
            auto* const records = static_cast<unsigned char*>(fields->records);
            state.baseArmed = true;
            if (records != nullptr) {
                typedef int CountWord __attribute__((may_alias));
                const int count = *reinterpret_cast<volatile CountWord*>(records - 4);
                void* const allocation = records - 4;
                using DestroyArray = void NFS_STDCALL(void*, unsigned, int, void*);
                ::nfs::array::DestroyElements(
                    records, 0xcu, count, reinterpret_cast<::nfs::array::ElementLifetimeCallback*>(CodeAddress<void*>(0x005b6dc0u)));
                memory::runtime::Release(allocation);
            }
            fields->records = nullptr;
            fields->unknown_10 = 0;
            fields->table = NFS_AT(rdata_008A2C14);
            state.baseArmed = false;
        },
        +[](void* payload) {
            auto& state = *static_cast<Destruction*>(payload);
            if (state.baseArmed) {
                state.baseArmed = false;
                FEOwningListNode::RestoreBaseDispatchStorage(state.cell);
            }
        }, &state);
}

__attribute__((noipa))
FEObjectCell* FEObjectCell::DeleteHeld(
    FEObjectCell* self, const volatile unsigned char* incomingFlags) {
    Destroy(self);
    // Native 5C06E8 reads this BYTE from the original packet after destruction.
    if ((*incomingFlags & 1u) != 0) {
        using DestroyVirtual = void NFS_THISCALL(FEObjectCell*, unsigned);
        auto* const fields = static_cast<volatile FEObjectCell*>(self);
        DestroyVirtual* const destroy =
            *reinterpret_cast<DestroyVirtual* volatile*>(fields->table);
        destroy(self, 0u);
        FEFixedCellPool::ReleaseObjects(
            reinterpret_cast<FEFixedCellPool*>(NFS_AT(bss_0091DD3C)), self);
    }
    return self;
}

}  // namespace nfs::frontend
