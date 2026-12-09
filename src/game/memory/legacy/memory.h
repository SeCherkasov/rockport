#pragma once

#include "core/original.h"
#include "game/memory/allocation/heap.h"
#include "game/memory/allocation/attribute_allocator.h"
#include "game/memory/pools/fast_memory.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::memory {
}  // namespace nfs::memory



// Memory.
//
// There are three levels here, and the whole subsystem is only comprehensible
// once they are kept apart. Confusing two of them is what broke the game once
// already, so they are spelled out.
//
//   1. GeneralHeap and its fixed pool registry. Everything else stands on it.
//   2. gFastMem, a pool for blocks up to 1024 bytes. Free lists in steps of
//      16, no coalescing, no block headers.
//   3. The current allocator: a pointer to an object with a two-slot vtable,
//      swapped while attribute files are being read.
//
// A block must go back to the level it came from. Since level 3 is a pointer
// that moves, "where it came from" is not a property of the block — nothing
// records it — but of the moment. See DrainCollectionQueue for what that costs.

namespace nfs::memory {

void* AllocAccounted(unsigned size, const char* tag);
void FreeAccounted(void* block, unsigned size, const char* tag);

// ---------------------------------------------------------------------------
// The general heap: see game/memory/allocation/heap.h.

// ---------------------------------------------------------------------------
// gFastMem, the small-block pool.

// Blocks of this size and under come from the free lists; larger ones are
// passed straight to the heap, by both the pool and every allocator below.
inline FastMem* const kFastMem = reinterpret_cast<FastMem*>(NFS_AT_INT(fastMemoryPool));
inline bool Refill(FastMem* self, unsigned bucket) { return self->Refill(bucket); }

// Physical entries used by remaining legacy consumers.
void* NFS_THISCALL FastMemAlloc(FastMem*, unsigned, const char*);
void NFS_THISCALL FastMemFree(FastMem*, void*, unsigned, const char*);

// The tag the original passes when freeing a list node. Ours is a different
// string at a different address, which is only safe because it is never read.
inline const char* const kStlTag = "STL";

// For the call sites that reach the pool directly, bypassing the current
// allocator, because the original does the same there.
inline void* PoolAlloc(unsigned size, const char* tag) {
    return kFastMem->Allocate(size, tag);
}
inline void PoolFree(void* block, unsigned size, const char* tag) {
    kFastMem->Free(block, size, tag);
}

}  // namespace nfs::memory
