#pragma once

#include "core/original.h"
#include <cstddef>

namespace nfs::frontend {

struct __attribute__((may_alias)) FEFixedCell {
    unsigned table;
    FEFixedCell* next;
    FEFixedCell* previous;
    unsigned char unknown_0c[0x14];
};

// The complete 256-cell block constructed by the key pool.
struct __attribute__((may_alias)) FEFixedCellBlock {
    unsigned table;
    FEFixedCellBlock* next;
    FEFixedCellBlock* previous;
    FEFixedCell cells[256];
    unsigned freeListTable;
    unsigned freeCount;
    FEFixedCell* firstFree;
    FEFixedCell* lastFree;
    unsigned activeCount;

    static FEFixedCellBlock* NFS_THISCALL Build(FEFixedCellBlock* self);

private:
    void ConstructCells();
    void InitializeFreeList();
    void AppendFreeCell(unsigned address);
};

// Only the cell linkage and stride are owned here; element payloads remain opaque.
struct __attribute__((may_alias)) FETrackCell {
    unsigned table;
    FETrackCell* next;
    FETrackCell* previous;
    unsigned char unknown_0c[0x28];
};

struct __attribute__((may_alias)) FETrackCellBlock {
    unsigned table;
    FETrackCellBlock* next;
    FETrackCellBlock* previous;
    FETrackCell cells[32];
    unsigned freeListTable;
    unsigned freeCount;
    FETrackCell* firstFree;
    FETrackCell* lastFree;
    unsigned activeCount;

    static FETrackCellBlock* NFS_THISCALL Build(FETrackCellBlock* self);

private:
    void ConstructCells();
    void InitializeFreeList();
    void AppendFreeCell(unsigned address);
};

static_assert(sizeof(FETrackCell) == 0x34);
static_assert(offsetof(FETrackCellBlock, cells) == 0xc);
static_assert(offsetof(FETrackCellBlock, freeListTable) == 0x68c);
static_assert(offsetof(FETrackCellBlock, freeCount) == 0x690);
static_assert(offsetof(FETrackCellBlock, firstFree) == 0x694);
static_assert(offsetof(FETrackCellBlock, lastFree) == 0x698);
static_assert(offsetof(FETrackCellBlock, activeCount) == 0x69c);
static_assert(sizeof(FETrackCellBlock) == 0x6a0);

// A pooled cell owns only the record-array pointer, not an embedded vector header.
struct __attribute__((may_alias)) FEObjectCell {
    unsigned table;
    FEObjectCell* next;
    FEObjectCell* previous;
    unsigned unknown_0c;
    unsigned unknown_10;
    void* records;

    static FEObjectCell* NFS_THISCALL Initialize(FEObjectCell* self);
    static void NFS_THISCALL Destroy(FEObjectCell* self);
    static FEObjectCell* NFS_THISCALL Delete(FEObjectCell* self, unsigned flags);

private:
    static FEObjectCell* DeleteHeld(FEObjectCell* self,
                                    const volatile unsigned char* incomingFlags);
};

struct __attribute__((may_alias)) FEObjectCellBlock {
    unsigned table;
    FEObjectCellBlock* next;
    FEObjectCellBlock* previous;
    FEObjectCell cells[64];
    unsigned freeListTable;
    unsigned freeCount;
    FEObjectCell* firstFree;
    FEObjectCell* lastFree;
    unsigned activeCount;

    static FEObjectCellBlock* NFS_THISCALL Build(FEObjectCellBlock* self);

private:
    void ConstructCells();
    void InitializeFreeList();
    void AppendFreeCell(unsigned address);
};

static_assert(sizeof(FEObjectCell) == 0x18);
static_assert(offsetof(FEObjectCell, records) == 0x14);
static_assert(offsetof(FEObjectCellBlock, cells) == 0xc);
static_assert(offsetof(FEObjectCellBlock, freeListTable) == 0x60c);
static_assert(offsetof(FEObjectCellBlock, freeCount) == 0x610);
static_assert(offsetof(FEObjectCellBlock, firstFree) == 0x614);
static_assert(offsetof(FEObjectCellBlock, lastFree) == 0x618);
static_assert(offsetof(FEObjectCellBlock, activeCount) == 0x61c);
static_assert(sizeof(FEObjectCellBlock) == 0x620);

// All three fixed-cell families share this observed manager prefix. Their
// element arrays end at different free-list offsets; total manager size is not claimed.
struct __attribute__((may_alias)) FEFixedCellPool {
    unsigned table;
    unsigned blockCount;
    void* firstBlock;
    void* lastBlock;

    static void NFS_THISCALL ReleaseKeys(FEFixedCellPool* self, void* item);
    static void NFS_THISCALL ReleaseTracks(FEFixedCellPool* self, void* item);
    static void NFS_THISCALL ReleaseObjects(FEFixedCellPool* self, void* item);

    // Original entries expose opaque terminal EAX to two forwarding callers.
    // These bits have no success, pointer, or count interpretation.
    static unsigned NFS_THISCALL ReleaseKeysRaw(FEFixedCellPool* self, void* item);
    static unsigned NFS_THISCALL ReleaseTracksRaw(FEFixedCellPool* self, void* item);
    static unsigned NFS_THISCALL ReleaseObjectsRaw(FEFixedCellPool* self, void* item);

private:
    static unsigned ReleaseHeld(FEFixedCellPool* self, void* volatile* incomingItem,
                                unsigned incomingEax, unsigned freeListOffset);
};

static_assert(sizeof(FEFixedCell) == 0x20);
static_assert(offsetof(FEFixedCellBlock, cells) == 0xc);
static_assert(offsetof(FEFixedCellBlock, freeListTable) == 0x200c);
static_assert(offsetof(FEFixedCellBlock, freeCount) == 0x2010);
static_assert(offsetof(FEFixedCellBlock, firstFree) == 0x2014);
static_assert(offsetof(FEFixedCellBlock, lastFree) == 0x2018);
static_assert(offsetof(FEFixedCellBlock, activeCount) == 0x201c);
static_assert(sizeof(FEFixedCellBlock) == 0x2020);
static_assert(offsetof(FEFixedCellPool, blockCount) == 4);
static_assert(offsetof(FEFixedCellPool, firstBlock) == 8);
static_assert(offsetof(FEFixedCellPool, lastBlock) == 0xc);

}  // namespace nfs::frontend
