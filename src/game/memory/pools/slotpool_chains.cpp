#include "game/memory/pools/slotpool.h"

#include <bit>

#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::memory {
namespace {
ObjPoolNode* Next(const ObjPoolNode* node) {
    return static_cast<const volatile ObjPoolNode*>(node)->next;
}

void StoreNext(void* node, ObjPoolNode* next) {
    // Nodes and the last-output pointer may alias the pool header.
    __builtin_memcpy(node, &next, sizeof(next));
    asm volatile("" : : : "memory");
}
}

int SlotPool::FindIndex(const SlotPool* first, const void* item) {
    if (first == nullptr) return -1;
    // All blocks use the first block's stride (45F1C9), even after advancing.
    const unsigned stride = static_cast<const volatile SlotPool*>(first)->stride;
    unsigned before = 0;
    for (auto* block = static_cast<const volatile SlotPool*>(first);
         block != nullptr; block = block->objects.nextBlock) {
        const unsigned offset = reinterpret_cast<unsigned>(item) -
                                reinterpret_cast<unsigned>(block) - 0x30u;
        const int index = std::bit_cast<int>(offset / stride);
        if (index >= 0 && index < block->blockSlots)
            return std::bit_cast<int>(before + static_cast<unsigned>(index));
        before += static_cast<unsigned>(block->blockSlots);
    }
    return -1;
}

__attribute__((noipa)) void* SlotPool::AllocateChain(int count, void** last) {
    return AllocateChainIncoming(count, last);
}

void* SlotPool::AllocateChainIncoming(int count, void** const volatile& last) {
    if (count == 0) return nullptr;
    auto* const pool = static_cast<volatile SlotPool*>(this);
    const int available = std::bit_cast<int>(
        static_cast<unsigned>(pool->totalSlots) -
        static_cast<unsigned>(pool->objects.count));
    if (available < count) {
        if ((pool->objects.flags & 1u) == 0) return nullptr;
        int grow = pool->blockSlots / 4 + 1;
        if (grow < count) grow = count;
        Expand(grow);
    }

    ObjPoolNode* const head = pool->objects.head;
    if (head == nullptr) return nullptr;
    ObjPoolNode* tail = head;
    const int links = std::bit_cast<int>(static_cast<unsigned>(count) - 1u);
    for (int stepped = 0; stepped < links; ++stepped) {
        tail = Next(tail);
        if (tail == nullptr) return nullptr;
    }

    // Detach only after the complete run has been found. The original output
    // cell is captured after publishing head, before clearing the tail link.
    pool->objects.head = Next(tail);
    void** const lastOutput = last;
    StoreNext(tail, nullptr);
    if (lastOutput != nullptr) StoreNext(lastOutput, tail);

    const int previous = pool->objects.count;
    const int peak = pool->objects.peak;
    const int taken = std::bit_cast<int>(static_cast<unsigned>(previous) +
                                         static_cast<unsigned>(count));
    pool->objects.count = taken;
    if (taken > peak) pool->objects.peak = taken;

    if ((pool->objects.flags & 2u) != 0) {
        for (ObjPoolNode* node = head; node != nullptr; node = Next(node)) {
            const int words = std::bit_cast<int>(pool->stride) >> 2;
            if (words > 1) {
                void* const payload = reinterpret_cast<void*>(
                    reinterpret_cast<unsigned>(node) + 4u);
                FillWords(payload, 0u, static_cast<unsigned>(words - 1));
            }
        }
    }
    return head;
}

int NFS_THISCALL IndexOf_45f1c0(const void* self, const void* item) {
    return SlotPool::FindIndex(static_cast<const SlotPool*>(self), item);
}

int bGetSlotNumber(void* pool, const void* item) {
    return SlotPool::FindIndex(static_cast<const SlotPool*>(pool), item);
}

__attribute__((noipa)) void* NFS_THISCALL TakeChunks_465fd0(
    void* self, int count, void** last) {
    // Preserve the physical last-pointer formal across Expand and head writes.
    if (count == 0) return nullptr;
    return static_cast<SlotPool*>(self)->AllocateChainIncoming(count, last);
}
} // namespace nfs::memory

NFS_BIND_CODE(0x0045f1c0, nfs::memory::IndexOf_45f1c0);
NFS_DIAGNOSTIC_CODE(0x0045f1c0, nfs::memory::IndexOf_45f1c0);
NFS_BIND_CODE(0x00463d00, nfs::memory::bGetSlotNumber);
NFS_DIAGNOSTIC_CODE(0x00463d00, nfs::memory::bGetSlotNumber);
NFS_BIND_CODE(0x00465fd0, nfs::memory::TakeChunks_465fd0);
NFS_DIAGNOSTIC_CODE(0x00465fd0, nfs::memory::TakeChunks_465fd0);
