#pragma once

#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "game/audio/state/audio_pool_storage.h"

// The audio subsystem's own heap pool, and the two calls everything in the
// mixer goes through to get memory out of it.
//
// The pool is not a fourth allocator on top of the three in game/memory: it is
// one of the general heap's sixteen pools, claimed at startup and addressed by
// index like any other. What is specific to audio is the wrapper — a fixed
// pair of flags, a name that the retail build never prints, and a fallback for
// the case where the pool is too full to serve the request.

namespace nfs::audio {

// The index of the pool inside the general heap, kept as a whole flags word
// rather than an index so that it can be handed to HeapLargestFreeBlock
// unchanged. -1 in the image, and it stays -1 until the pool is created.
inline int* const kPoolFlags = reinterpret_cast<int*>(NFS_AT_INT(data_008EE558));

// 0x004ABFC0 and 0x004AC010. Create takes the memory for the pool out of the
// general heap and registers it as a pool of its own; Destroy gives it back.
//
// Create's first argument is a flag that means "already done": it is nonzero
// on every path but the first, and the whole body is skipped.
void NFS_THISCALL AudioPoolCreate(AudioPool* self, unsigned already,
                                  unsigned size);
void NFS_THISCALL AudioPoolDestroy(AudioPool* self);

// 0x004AC040 and 0x004AC0E0.
//
// The name is a debug label. Nothing reads it in the retail build — the
// wrapper does not even load the argument — but it stays in the signature
// because every call site pushes it.
//
// from_bottom picks which end of the pool the block comes off. See
// memory::kHeapFromBottom: a clear bit means the top, which is what all but a
// handful of the call sites ask for.
void* NFS_THISCALL AudioAlloc(AudioPool* self, unsigned size, const char* name,
                              unsigned from_bottom);
void NFS_THISCALL AudioFree(AudioPool* self, void* block);

// 0x00700120: releases a nullable block through the general heap. The
// original cache self argument is retained; this entry does not read it.
void NFS_THISCALL Free_700120(void* cache, void* block);

// For our own call sites, which have no reason to spell out the pool.
inline void* Alloc(unsigned size, const char* name, unsigned from_bottom) {
    return AudioAlloc(kPool, size, name, from_bottom);
}
inline void Free(void* block) { AudioFree(kPool, block); }

}  // namespace nfs::audio
