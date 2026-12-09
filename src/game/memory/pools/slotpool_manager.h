#pragma once

#include "game/memory/pools/slotpool.h"

namespace nfs::memory {

struct SlotPoolManager {
    unsigned trackingMode;
    PoolLink pools;

    static SlotPoolManager* Construct(void* storage);
    static SlotPoolManager& Current();
    static void DestroyCurrent(void* pool);
    // A few native callers propagate the destroy operation's full EAX residue.
    static unsigned DestroyCurrentNative(void* pool) __attribute__((naked, noipa));
    SlotPool* Create(unsigned stride, unsigned count, unsigned tag, unsigned flags);
    void Track(SlotPool* pool);
    void Destroy(SlotPool* pool);
    PoolLink* ResetTracking();
    void ReclaimExpandedBlocks();
};

static_assert(offsetof(SlotPoolManager, trackingMode) == 0);
static_assert(offsetof(SlotPoolManager, pools) == 4);
static_assert(sizeof(SlotPoolManager) == 0xc);

}  // namespace nfs::memory
