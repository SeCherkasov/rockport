#pragma once

#include "game/memory/heap/general_heap.h"

// Compatibility declarations for existing game callers and address entries.
namespace nfs::memory {

// 0x004653D0. The whole allocator; the two names are debug labels that reach
// only the out-of-memory line and the recorder at 0x00463F90.
void* HeapAllocNamed(unsigned size, const char* name, const char* name2,
                     unsigned flags);

// 0x00465A70. The same with both names null, which is what everything calls.
//
// Unlike the pool, the heap does not zero what it returns. Under a debug fill
// it writes 0xAAAAAAAA over it instead, and that is the default.
void* HeapAlloc(unsigned size, unsigned flags);

// 0x004655F0. Takes no size: the header remembers it. It also tolerates a null
// pointer, which the pool does not.
void HeapFree(void* block);

// 0x00464080. The largest block the pool behind this flags word could still
// hand out — the whole word, not just the index: bits 8-18 are subtracted from
// the answer as the alignment they would cost.
//
// For pool 0 it answers with a constant and never looks at the pool, because
// the main pool starts empty and grows by asking the CRT for more; its free
// list says nothing about how much memory is available. That constant is what
// makes the redirect in HeapAllocNamed resolve the way it does — every
// unconfigured pool asks pool 0 first and is always told yes.
unsigned HeapLargestFreeBlock(unsigned flags);

// 0x00464050. The pool's free space, summed. Unlike the one above this takes a
// plain index and does not mask it: a flags word with anything in bits 4-31
// reads past the end of the table. Every caller passes 0.
unsigned HeapTotalFree(unsigned pool_index);

// 0x00460B80. Allocations since the process started. Never decremented.
unsigned HeapAllocationCount();

// 0x004640F0. The index of the pool of this name, or -1. Both tables are
// searched at every index, the pool's name and the delegate's alike.
int HeapFindPoolByName(const char* name);

// 0x00460A10. The lowest index that is free in all three senses: not reserved,
// no pool object, no delegate. -1 when there is none.
//
// The loop is written against the redirect table and steps twelve bytes at a
// time, stopping at 0x0090DF08 — one record short of 0x0090DF14, which is
// where a sixteenth record would end. So index 15 is never offered, and the
// audio pool below is the reason that matters: it takes whatever this returns
// and stores it as its flags word.
int HeapFindFreePool();

// 0x00460A40. Marks an index as spoken for without putting anything at it.
void HeapReservePool(int pool_index);

// 0x00464A50. Prints one pool's live blocks, if there is a pool at that index.
//
// The index is not masked, and the one caller that can pass -1 does: the audio
// allocator hands it its flags word, which is -1 until the pool is created. The
// read lands one dword below the table and the answer is whatever is there —
// zero in practice, so the call returns without printing. That is transcribed
// as it stands rather than guarded, because the guard would change which pool
// a nonzero word selects.
void HeapDumpPool(int pool_index, int unknown_a, int unknown_b);

// 0x00463E10 and 0x00463E50. The same walk of one pool's free list under its
// lock, summed and maximised. Neither is reached except through the two
// entry points above.
unsigned NFS_THISCALL HeapPoolTotalFree(HeapPool* self);
unsigned NFS_THISCALL HeapPoolLargestFree(HeapPool* self);

}  // namespace nfs::memory
