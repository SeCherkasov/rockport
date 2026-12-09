#pragma once

#include <cstddef>
#include "game/thread/system_mutex.h"

namespace nfs::memory {

// Ring records may alias the pointer-pair sentinels embedded in HeapPool.
// The twenty-byte header in front of every block the heap hands out.
struct __attribute__((may_alias)) HeapBlock {
    HeapBlock* next;                // +0x00  may point at the pool's sentinel
    HeapBlock* prev;                // +0x04
    unsigned char pool;             // +0x08  which pool it came from
    unsigned char tag;              // +0x09  kBlockAllocated while live
    unsigned short padding;         // +0x0a  bytes skipped in front of this
    unsigned taken;                 // +0x0c  what the pool took, not what was asked
    unsigned size;                  // +0x10  what was asked for
};
static_assert(sizeof(HeapBlock) == 0x14, "block header is 20 bytes");

// A block that is not handed out. Sixteen bytes, not twenty, and a different
// shape: the size covers the whole free run including this header, and the
// magic is a constant rather than a live/dead flag. The list is kept in
// ascending address order.
struct __attribute__((may_alias)) HeapFreeBlock {
    HeapFreeBlock* next;            // +0x00
    HeapFreeBlock* prev;            // +0x04
    unsigned size;                  // +0x08  the run, these sixteen included
    unsigned magic;                 // +0x0c  0x44443333
};
static_assert(sizeof(HeapFreeBlock) == 0x10, "free block header is 16 bytes");


struct __attribute__((may_alias)) HeapChunk {
    void* next;
    void* prev;
    void* data;
    unsigned size;
};
static_assert(sizeof(HeapChunk) == 0x10);
static_assert(offsetof(HeapChunk, data) == 0x8);
static_assert(offsetof(HeapChunk, size) == 0xc);

// The proven pool prefix. Fixed storage uses a 0x64 stride; the final slot
// word is not touched by the pool algorithms.
struct HeapPool {
    const char* name;
    void* free_next;
    void* free_prev;
    HeapBlock* list_next;
    HeapBlock* list_prev;
    HeapChunk* chunks_next;
    HeapChunk* chunks_prev;
    unsigned range_base;
    unsigned range_size;
    int alloc_count;
    unsigned allocations;
    unsigned total;
    unsigned used;
    unsigned peak_used;
    unsigned free;
    unsigned free_at_peak;
    unsigned char debug_fill;
    unsigned char tracing;
    unsigned char unk_42[2];
    thread::SystemMutex mutex;

    void Initialize(void* base, unsigned size, const char* name);
    void Close();
    void* Allocate(unsigned size, unsigned alignment, unsigned offset,
                   unsigned fromBottom, unsigned smallestFit, unsigned* taken);
    void AddFreeMemory(void* memory, unsigned taken, const void* scratch);
    void AddMemory(void* memory, unsigned size);
    void TakeFreeBlock(HeapFreeBlock* block, unsigned size);
    unsigned TotalFree();
    unsigned LargestFree();
    int SumMatching(const char* pattern);
    HeapBlock* Find(const void* key);
    int GetAllocations(void** out, int capacity);
    void PrintAllocations(int first, int last);
    void PrintAllocationsByAddress(int hold, int allow);
    void Verify(unsigned char deep);
};
static_assert(offsetof(HeapPool, free_next) == 0x4);
static_assert(offsetof(HeapPool, list_next) == 0xc);
static_assert(offsetof(HeapPool, chunks_next) == 0x14);
static_assert(offsetof(HeapPool, range_base) == 0x1c);
static_assert(offsetof(HeapPool, alloc_count) == 0x24);
static_assert(offsetof(HeapPool, total) == 0x2c);
static_assert(offsetof(HeapPool, peak_used) == 0x34);
static_assert(offsetof(HeapPool, debug_fill) == 0x40);
static_assert(offsetof(HeapPool, tracing) == 0x41);
static_assert(offsetof(HeapPool, mutex) == 0x44);
static_assert(sizeof(HeapPool) == 0x60);

}  // namespace nfs::memory
