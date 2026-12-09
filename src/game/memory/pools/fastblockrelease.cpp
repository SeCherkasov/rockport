#include "game/memory/pools/fast_memory.h"
#include "game/memory/heap/general_heap.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"




// Giving back the block of a small counted buffer (count of 16-byte units
// at +0x0, block at +0x8): large blocks go to the general heap, small ones
// onto the size lists that start at 0x00925B30 (gFastMem). The static
// message static initializer registers it for storage at 0x009203C8.

namespace nfs::memory {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x004655F0 Heap_Free: cdecl, one stack word.

// 0x005D0560, 50 bytes. Nothing without a block. A block of more than
// 0x400 bytes (the count times 16) goes to Heap_Free; a smaller one is
// pushed onto the free list at 0x00925B30 + 4 * ((bytes - 1) >> 4), its
// first word taking the old head. The block word is left as it is.
// Thiscall, bare `ret`.
void NFS_THISCALL ReleaseBlock_5d0560(void* self) {
    void** const block = At<void**>(self, 0x8);
    if (block == nullptr) {
        return;
    }
    const unsigned bytes = At<unsigned>(self, 0x0) << 4;
    if (bytes > 0x400u) {
        ::nfs::memory::GeneralHeap::Free(block);
        return;
    }
    void** const lists = reinterpret_cast<void**>(NFS_AT(fastMemoryPool));
    const unsigned index = (bytes - 1u) >> 4;
    *block = lists[index];
    lists[index] = block;
}

}  // namespace nfs::memory

NFS_BIND_CODE(0x005d0560, nfs::memory::ReleaseBlock_5d0560);
NFS_DIAGNOSTIC_CODE(0x005d0560, nfs::memory::ReleaseBlock_5d0560);
