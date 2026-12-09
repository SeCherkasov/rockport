#pragma once

#include "core/original.h"
#include "game/frontend/storage/slot_pool.h"

#include <cstddef>

namespace nfs::frontend {

// Observed list prefix; no total size or constructor is claimed here.
struct __attribute__((may_alias)) FEMultiPool {
    unsigned char unknown_00[4];
    unsigned poolCount;
    FESlotPool* firstPool;
    FESlotPool* lastPool;

    static void* NFS_THISCALL Allocate(FEMultiPool* self, unsigned size);
    static void NFS_THISCALL Release(FEMultiPool* self, void* slot);

private:
    static void* NFS_THISCALL AllocateHeld(FEMultiPool* self, unsigned size);
    static void NFS_THISCALL ReleaseHeld(FEMultiPool* self, void* slot);

    FESlotPool* FindStridePool(unsigned size);
    static FESlotPool* CreateStridePool(unsigned size);
    void LinkPool(FESlotPool* pool);
    void ReleaseEmptyPool(FESlotPool* pool);
};

static_assert(offsetof(FEMultiPool, poolCount) == 4);
static_assert(offsetof(FEMultiPool, firstPool) == 8);
static_assert(offsetof(FEMultiPool, lastPool) == 0xc);

}  // namespace nfs::frontend
