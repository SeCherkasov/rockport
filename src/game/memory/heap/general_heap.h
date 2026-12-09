#pragma once

#include "core/original.h"
#include "game/memory/heap/pool.h"
#include "game/memory/original_data/objects.h"
#include "game/world/original_data/objects.h"

namespace nfs::memory {

// Packed flags: pool low nibble, bottom0x40, smallest-fit0x80. Alignment
// is (flags>>6)&0x1ffc (zero=>16), payload offset is (flags>>17)&0x1ffc.
inline constexpr unsigned kHeapFromBottom = 0x40;

// Sixteen of each, and the index is four bits wide, so the two loops that walk
// them cover the whole space.
inline constexpr unsigned kPoolCount = 16;

// The byte at +0x09 of a live block. Zero once it has been freed.
inline constexpr unsigned char kBlockAllocated = 0x22;

// An allocator standing in for a pool. Every slot is cdecl and takes the
// object at +0x04 as its first argument; the pair at +0x08 is the address
// range by which Heap_Free recognises a block as this delegate's.
struct HeapDelegate {
    const char* name;                                           // +0x00
    void* context;                                              // +0x04
    unsigned range_base;                                        // +0x08
    unsigned range_size;                                        // +0x0c
    void* (*alloc)(void*, unsigned, const char*, const char*, unsigned);  // +0x10
    void (*free)(void*, void*);                                 // +0x14
    unsigned (*total_free)(void*);                              // +0x18
    unsigned (*largest_free)(void*);                            // +0x1c
};

// One record per pool. Empty in the image; the lazy init fills pool 0's and
// the game fills the rest as it registers pools.
struct HeapRedirect {
    // Nonzero means the index is spoken for even before a pool object exists
    // at it: HeapReservePool sets it, and HeapFindFreePool refuses to hand out
    // an index whose byte is set. Nothing else in the image reads it.
    unsigned char reserved;         // +0x00
    unsigned char invert_top;       // +0x01  nonzero flips kHeapFromBottom
    unsigned char unknown_02[2];
    int alternate;                  // +0x04  pool to try instead; -1 for none
    HeapDelegate* delegate;         // +0x08
};
static_assert(sizeof(HeapRedirect) == 12, "redirect record is 12 bytes");

// Set by the lazy init and cleared when the main pool goes away. Also read by
// the two heap reports at 0x004609E1 and 0x00460AD1.
inline int* const kHeapReady = reinterpret_cast<int*>(NFS_AT_INT(bss_0090E688));

// Allocations since the process started, and the one to stop on. The second is
// -1 in the image, so the tripwire never fires.
inline int* const kAllocCounter = reinterpret_cast<int*>(NFS_AT_INT(bss_0090E678));
inline const int* const kAllocBreak = reinterpret_cast<const int*>(NFS_AT_INT(data_008ED3B4));

// How often to verify a pool, in allocations. Zero, and nothing sets it.
inline const int* const kCheckPeriod = reinterpret_cast<const int*>(NFS_AT_INT(bss_0090E660));

class GeneralHeap {
public:
    static void* AllocateNamed(unsigned size, const char* name, const char* name2, unsigned flags);
    static void* Allocate(unsigned size, unsigned flags);
    static void Free(void* block);
    static unsigned TotalFree(unsigned pool_index);
    static unsigned LargestFreeBlock(unsigned flags);
    // 64B0E0: publish the primary-pool free sample and the existing second counter word.
    static void __attribute__((force_align_arg_pointer)) SampleCounters();
    static unsigned AllocationCount();
    static int FindPoolByName(const char* name);
    static HeapPool* ActivePool(unsigned index);
    static const char* PoolName(unsigned index);
    static void SetPoolOverride(unsigned index, HeapDelegate* delegate);
    static int FindFreePool();
    static void ReservePool(int pool_index);
    static void DumpPool(int pool_index, int unknown_a, int unknown_b);
    static void CreatePool(int index, unsigned base, unsigned size, const char* name);
    static void ClosePool(int index);
    static void InitializePersistentPool(unsigned size);
    static unsigned char SetTracing(unsigned index, unsigned char enabled);
    static void Initialize();
    static void Shutdown();
    static void VerifyPool(int pool_index);
    static void TakeFreeBlock(int pool_index, HeapFreeBlock* block, unsigned size);
    static int GetAllocations(int pool_index, void** out, int capacity);
    static void AddPoolMemory(int pool_index, void* block, unsigned size);
    static void PrintPoolAllocations(int pool_index, int first, int last);
    static unsigned SumByName(const char* name, int poolIndex);
    static void* Find(int poolIndex, const void* key);
    static unsigned char SetDebugFill(int index, unsigned char fill);
    static void SetTopDirection(int index, unsigned char invert);
    static void SetAlternatePool(int index, int alternate);
    static unsigned PoolSize(int index);
};

}  // namespace nfs::memory
