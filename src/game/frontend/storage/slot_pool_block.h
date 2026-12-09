#pragma once

#include "core/original.h"

#include <cstddef>

namespace nfs::frontend {

// One owned allocation divided into 32 fixed-stride slots. The bitmap is
// scanned as bytes; stride and used count are separate native WORDs.
struct __attribute__((may_alias)) FESlotPoolBlock {
    unsigned table;
    FESlotPoolBlock* next;
    FESlotPoolBlock* previous;
    unsigned short stride;
    unsigned short used;
    unsigned char bitmap[4];
    void* storage;

    static FESlotPoolBlock* NFS_THISCALL Initialize(
        FESlotPoolBlock* self, unsigned short stride);
    FESlotPoolBlock* InitializeBorrowed(volatile unsigned short& stride);
    static void NFS_THISCALL Destroy(FESlotPoolBlock* self);
    static void* NFS_THISCALL Allocate(FESlotPoolBlock* self);
    static void NFS_THISCALL Release(FESlotPoolBlock* self, void* slot);

private:
    unsigned FindFreeBit();
};

static_assert(offsetof(FESlotPoolBlock, next) == 4);
static_assert(offsetof(FESlotPoolBlock, previous) == 8);
static_assert(offsetof(FESlotPoolBlock, stride) == 0xc);
static_assert(offsetof(FESlotPoolBlock, used) == 0xe);
static_assert(offsetof(FESlotPoolBlock, bitmap) == 0x10);
static_assert(offsetof(FESlotPoolBlock, storage) == 0x14);
static_assert(sizeof(FESlotPoolBlock) == 0x18);

}  // namespace nfs::frontend
