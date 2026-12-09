#include "game/memory/heap/general_heap.h"
#include "game/memory/pools/slotpool_manager.h"

#include <bit>
#include <limits>

#include "core/hook.h"
#include "core/original.h"
#include "game/memory/allocation/heap.h"

namespace nfs::memory {
namespace {
SlotPool* NextBlock(const SlotPool* block) {
    return static_cast<const volatile SlotPool*>(block)->objects.nextBlock;
}

ObjPoolNode* NextFree(const ObjPoolNode* node) {
    return static_cast<const volatile ObjPoolNode*>(node)->next;
}

bool BelongsToBlock(const SlotPool* block, const ObjPoolNode* node) {
    // FindIndex holds this block's stride while walking later blocks. The
    // second bound distinguishes this block from an expanded successor.
    const int index = SlotPool::FindIndex(block, node);
    return index >= 0 &&
           index < static_cast<const volatile SlotPool*>(block)->blockSlots;
}

bool BelongsToFirstBlock(const SlotPool* block, const ObjPoolNode* node) {
    const auto* const state = static_cast<const volatile SlotPool*>(block);
    const unsigned stride = state->stride;
    const unsigned offset = reinterpret_cast<unsigned>(node) -
                            reinterpret_cast<unsigned>(block) - 0x30u;
    const int index = std::bit_cast<int>(offset / stride);
    if (index < 0 || index >= state->blockSlots) return false;
    // Preserve the second bound read in BelongsToBlock after FindIndex.
    return index < state->blockSlots;
}

void CountAllocatedSlots(SlotPool* root) {
    constexpr unsigned kHeaderLimit = 64;
    unsigned headers[kHeaderLimit];
    unsigned headerCount = 1;
    headers[0] = reinterpret_cast<unsigned>(root);
    unsigned slots = 0;
    bool bounded = headers[0] <=
        std::numeric_limits<unsigned>::max() - sizeof(SlotPool);
    for (SlotPool* block = NextBlock(root); block != nullptr;
         block = NextBlock(block)) {
        auto* const state = static_cast<volatile SlotPool*>(block);
        const int count = state->blockSlots;
        state->objects.count = count;
        if (bounded) {
            const unsigned address = reinterpret_cast<unsigned>(block);
            if (headerCount == kHeaderLimit || address >
                    std::numeric_limits<unsigned>::max() - sizeof(SlotPool)) {
                bounded = false;
            } else {
                for (unsigned i = 0; i != headerCount; ++i) {
                    if (address < headers[i] + sizeof(SlotPool) &&
                        headers[i] < address + sizeof(SlotPool)) {
                        bounded = false;
                        break;
                    }
                }
                if (bounded) headers[headerCount++] = address;
            }
        }
        // Before any heap callback, a nonnegative bounded chain cannot make
        // a successor's cumulative FindIndex fall inside its first block.
        if (count < 0 || static_cast<unsigned>(count) >
                static_cast<unsigned>(std::numeric_limits<int>::max()) - slots ||
            state->stride == 0) {
            bounded = false;
        } else {
            slots += static_cast<unsigned>(count);
        }
    }
    for (ObjPoolNode* node = static_cast<volatile SlotPool*>(root)->objects.head;
         node != nullptr; node = NextFree(node)) {
        for (SlotPool* block = NextBlock(root); block != nullptr;
             block = NextBlock(block)) {
            if (!(bounded ? BelongsToFirstBlock(block, node)
                          : BelongsToBlock(block, node))) continue;
            auto* const state = static_cast<volatile SlotPool*>(block);
            state->objects.count = std::bit_cast<int>(
                static_cast<unsigned>(state->objects.count) - 1u);
            break;
        }
    }
}

void RemoveBlockFreeNodes(SlotPool* root, SlotPool* block) {
    ObjPoolNode* volatile* link = &root->objects.head;
    for (ObjPoolNode* node = *link; node != nullptr;) {
        ObjPoolNode* const next = NextFree(node);
        if (BelongsToBlock(block, node)) {
            *link = next;
        } else {
            link = &node->next;
        }
        node = next;
    }
}
} // namespace

void SlotPool::ReclaimExpandedBlocks() {
    if (NextBlock(this) == nullptr) return;
    CountAllocatedSlots(this);

    SlotPool* previous = this;
    for (SlotPool* block = NextBlock(this); block != nullptr;) {
        SlotPool* const next = NextBlock(block);
        const auto* const state = static_cast<const volatile SlotPool*>(block);
        if (state->objects.count == 0) {
            RemoveBlockFreeNodes(this, block);
            auto* const root = static_cast<volatile SlotPool*>(this);
            const unsigned total = static_cast<unsigned>(root->totalSlots);
            const unsigned removed = static_cast<unsigned>(state->blockSlots);
            root->totalSlots = std::bit_cast<int>(total - removed);
            static_cast<volatile SlotPool*>(previous)->objects.nextBlock =
                NextBlock(block);
            GeneralHeap::Free(block);
        } else {
            previous = block;
        }
        // HeapFree may alter the links; the original retains the saved next.
        block = next;
    }
}

void SlotPoolManager::ReclaimExpandedBlocks() {
    PoolLink* const sentinel = &pools;
    PoolLink* item = static_cast<volatile PoolLink*>(sentinel)->next;
    while (item != sentinel) {
        reinterpret_cast<SlotPool*>(item)->ReclaimExpandedBlocks();
        // Read after reclamation, which can call the heap and change tracking.
        item = static_cast<volatile PoolLink*>(item)->next;
    }
}

void NFS_THISCALL SweepPool_465900(void* self) {
    static_cast<SlotPool*>(self)->ReclaimExpandedBlocks();
}
void NFS_THISCALL ResetAll_465a50(void* self) {
    static_cast<SlotPoolManager*>(self)->ReclaimExpandedBlocks();
}
} // namespace nfs::memory

NFS_BIND_CODE(0x00465900, nfs::memory::SweepPool_465900);
NFS_DIAGNOSTIC_CODE(0x00465900, nfs::memory::SweepPool_465900);
NFS_BIND_CODE(0x00465a50, nfs::memory::ResetAll_465a50);
NFS_DIAGNOSTIC_CODE(0x00465a50, nfs::memory::ResetAll_465a50);
