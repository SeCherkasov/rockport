#pragma once

#include "game/memory/pools/objpool.h"

namespace nfs::memory {

// A block header followed by blockSlots slots, each stride bytes long.
struct SlotPool {
    ObjPool objects;
    unsigned allocationFlags;
    int blockSlots;
    unsigned stride;
    int totalSlots;

    static SlotPool* Create(unsigned stride, unsigned count, unsigned tag,
                            unsigned allocationFlags);
    void Expand(int count);
    void ReclaimExpandedBlocks();
    void* Allocate();
    static int FindIndex(const SlotPool* first, const void* item);
    void* AllocateChain(int count, void** last);
    __attribute__((noipa)) void* AllocateChainIncoming(
        int count, void** const volatile& last);
    void* TakeFree() { return objects.TakeFree(); }
    void ReleaseObject(void* block) { objects.ReleaseObject(block); }
    void ReleaseChain(void* chain, ObjPoolNode** tail) { objects.ReleaseChain(chain, tail); }
    void Release(void* block);
    void RebuildFreeList();
    int IsFull() const;
    void VerifyIntegrity();
    void* AllocatedSlot(int which);
};

static_assert(offsetof(SlotPool, objects) == 0);
static_assert(offsetof(SlotPool, allocationFlags) == 0x20);
static_assert(offsetof(SlotPool, blockSlots) == 0x24);
static_assert(offsetof(SlotPool, stride) == 0x28);
static_assert(offsetof(SlotPool, totalSlots) == 0x2c);
static_assert(sizeof(SlotPool) == 0x30);

}  // namespace nfs::memory
