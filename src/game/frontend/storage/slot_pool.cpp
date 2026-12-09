#include "game/frontend/storage/slot_pool.h"

#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"

namespace nfs::frontend {
namespace {
typedef unsigned short Half __attribute__((may_alias));

struct Allocation {
    FESlotPool* pool;
    FESlotPoolBlock* volatile placement;
    void* result;
    volatile bool armed;
};

void ReleasePlacement(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    if (state.armed) {
        state.armed = false;
        memory::runtime::Release(state.placement);
    }
}
}  // namespace

FESlotPoolBlock* FESlotPool::FindAvailableBlock() {
    auto* const fields = static_cast<volatile FESlotPool*>(this);
    FESlotPoolBlock* block = fields->firstBlock;
    while (block != nullptr) {
        auto* const blockFields = static_cast<volatile FESlotPoolBlock*>(block);
        if (blockFields->used != 32u) {
            return block;
        }
        block = blockFields->next;
    }
    return nullptr;
}

void FESlotPool::LinkNewBlock(FESlotPoolBlock* block) {
    auto* const fields = static_cast<volatile FESlotPool*>(this);
    auto* const blockFields = static_cast<volatile FESlotPoolBlock*>(block);
    FESlotPoolBlock* const head = fields->firstBlock;
    blockFields->next = head;
    if (head != nullptr) {
        static_cast<volatile FESlotPoolBlock*>(head)->previous = block;
    }
    blockFields->previous = nullptr;
    FESlotPoolBlock* const tail = fields->lastBlock;
    fields->firstBlock = block;
    if (tail == nullptr) {
        fields->lastBlock = block;
    }
    fields->blockCount = fields->blockCount + 1u;
}

void* NFS_THISCALL FESlotPool::Allocate(FESlotPool* self) {
    Allocation state{self, nullptr, nullptr, false};
    const auto operation = [](void* payload) {
        auto& state = *static_cast<Allocation*>(payload);
        FESlotPoolBlock* block = state.pool->FindAvailableBlock();
        if (block == nullptr) {
            // Original operator-new seam; its policy remains the provider's.
            block = static_cast<FESlotPoolBlock*>(
                ::nfs::memory::runtime::Allocate(0x18u));
            state.placement = block;
            state.armed = true;
            if (block != nullptr) {
                const unsigned short stride =
                    *reinterpret_cast<const volatile Half*>(&state.pool->slotStride);
                block = FESlotPoolBlock::Initialize(block, stride);
            }
            if (block != nullptr) {
                state.pool->LinkNewBlock(block);
            }
        }
        // Native also calls through a null block after failed allocation.
        // The placement credit remains live through this final call.
        state.result = FESlotPoolBlock::Allocate(block);
        state.armed = false;
    };
    platform::RunWithRuntimeCleanup(operation, ReleasePlacement, &state);
    return state.result;
}

FESlotPoolBlock* FESlotPool::FindContainingBlock(unsigned slot) {
    FESlotPoolBlock* block = static_cast<volatile FESlotPool*>(this)->firstBlock;
    while (block != nullptr) {
        auto* const fields = static_cast<volatile FESlotPoolBlock*>(block);
        const unsigned base = reinterpret_cast<unsigned>(fields->storage);
        if (slot >= base) {
            const unsigned end = base + (static_cast<unsigned>(fields->stride) << 5);
            if (slot < end) {
                return block;
            }
        }
        block = fields->next;
    }
    return nullptr;
}

void FESlotPool::ReleaseEmptyBlock(FESlotPoolBlock* block) {
    // The accepted list operation may change links/table; load the deleting
    // destructor from the block only after that call returns.
    using RemoveNode = void NFS_THISCALL(void*, void*);
    CodeAt<RemoveNode>(0x005aef40u)(
        reinterpret_cast<void*>(reinterpret_cast<unsigned>(this) + 0xcu), block);
    using DeleteBlock = void NFS_THISCALL(FESlotPoolBlock*, unsigned);
    const unsigned table = static_cast<volatile FESlotPoolBlock*>(block)->table;
    auto* const destroy = *reinterpret_cast<DeleteBlock**>(table);
    destroy(block, 1u);
}

bool NFS_THISCALL FESlotPool::Release(FESlotPool* self, void* slot) {
    FESlotPoolBlock* const block = self->FindContainingBlock(
        reinterpret_cast<unsigned>(slot));
    if (block == nullptr) {
        return false;
    }
    FESlotPoolBlock::Release(block, slot);
    if (static_cast<volatile FESlotPoolBlock*>(block)->used == 0) {
        self->ReleaseEmptyBlock(block);
    }
    return true;
}
}  // namespace nfs::frontend
