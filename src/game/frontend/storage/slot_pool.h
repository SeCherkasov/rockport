#pragma once

#include "core/original.h"
#include "game/frontend/storage/slot_pool_block.h"

#include <cstddef>

namespace nfs::frontend {

// One stride class within FEMultiPool. The embedded list at +0x0c owns
// FESlotPoolBlocks; allocation reads only the low WORD of slotStride.
struct __attribute__((may_alias)) FESlotPool {
    unsigned table;
    FESlotPool* next;
    FESlotPool* previous;
    unsigned blockListTable;
    unsigned blockCount;
    FESlotPoolBlock* firstBlock;
    FESlotPoolBlock* lastBlock;
    unsigned slotStride;

    static void* NFS_THISCALL Allocate(FESlotPool* self);
    static bool NFS_THISCALL Release(FESlotPool* self, void* slot);

private:
    FESlotPoolBlock* FindAvailableBlock();
    FESlotPoolBlock* FindContainingBlock(unsigned slot);
    void LinkNewBlock(FESlotPoolBlock* block);
    void ReleaseEmptyBlock(FESlotPoolBlock* block);
};

static_assert(offsetof(FESlotPool, blockListTable) == 0xc);
static_assert(offsetof(FESlotPool, blockCount) == 0x10);
static_assert(offsetof(FESlotPool, firstBlock) == 0x14);
static_assert(offsetof(FESlotPool, lastBlock) == 0x18);
static_assert(offsetof(FESlotPool, slotStride) == 0x1c);
static_assert(sizeof(FESlotPool) == 0x20);

}  // namespace nfs::frontend
