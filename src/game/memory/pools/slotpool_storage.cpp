#include "game/memory/heap/general_heap.h"
#include "game/memory/pools/slotpool.h"

#include <new>

#include "core/hook.h"
#include "core/original.h"
#include "game/memory/allocation/heap.h"

namespace nfs::memory {

SlotPool* SlotPool::Create(unsigned stride, unsigned count, unsigned tag,
                           unsigned allocationFlags) {
    void* const storage = GeneralHeap::AllocateNamed(stride * count + 0x30u, nullptr, nullptr,
                                         allocationFlags);
    if (storage == nullptr) return nullptr;
    auto* const pool = ::new (storage) SlotPool;
    pool->blockSlots = static_cast<int>(count);
    pool->stride = stride;
    pool->objects.flags = 0xbu;
    pool->objects.head = nullptr;
    pool->objects.nextBlock = nullptr;
    pool->allocationFlags = allocationFlags;
    pool->objects.tag = tag;
    pool->totalSlots = static_cast<int>(count);
    pool->objects.count = 0;
    pool->objects.peak = 0;
    pool->RebuildFreeList();
    return pool;
}

void SlotPool::Expand(int count) {
    SlotPool* const grown = Create(stride, static_cast<unsigned>(count),
                                   objects.tag, allocationFlags);
    // The original does not guard failed growth before this header store.
    grown->objects.flags = objects.flags;
    SlotPool* tail = this;
    while (tail->objects.nextBlock != nullptr) tail = tail->objects.nextBlock;
    tail->objects.nextBlock = grown;
    const int product = static_cast<int>((static_cast<unsigned>(count) - 1u) * stride);
    const int last = product / 4;
    void* const lastNode = reinterpret_cast<void*>(reinterpret_cast<unsigned>(grown) +
                                                  0x30u + static_cast<unsigned>(last) * 4u);
    ObjPoolNode* const oldHead = objects.head;
    __builtin_memcpy(lastNode, &oldHead, sizeof(oldHead));
    __asm__ volatile("" : : : "memory");
    objects.head = grown->objects.head;
    grown->objects.head = nullptr;
    totalSlots = static_cast<int>(static_cast<unsigned>(totalSlots) + static_cast<unsigned>(count));
}

void* CreateArena_465d80(unsigned stride, unsigned count, unsigned tag, unsigned flags) {
    return SlotPool::Create(stride, count, tag, flags);
}
void NFS_THISCALL SlotPool_ExpandSlotPool(void* self, int count) {
    static_cast<SlotPool*>(self)->Expand(count);
}

}  // namespace nfs::memory

NFS_BIND_CODE(0x00465d80, nfs::memory::CreateArena_465d80);
NFS_DIAGNOSTIC_CODE(0x00465d80, nfs::memory::CreateArena_465d80);
NFS_BIND_CODE(0x00465de0, nfs::memory::SlotPool_ExpandSlotPool);
NFS_DIAGNOSTIC_CODE(0x00465de0, nfs::memory::SlotPool_ExpandSlotPool);
