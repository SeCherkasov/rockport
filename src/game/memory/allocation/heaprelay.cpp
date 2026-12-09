#include "game/memory/heap/general_heap.h"
#include "core/hook.h"
#include "core/original.h"




// zFoundation.obj: a stdcall front for the general heap. Nothing in the
// image refers to it.

namespace nfs::memory {

// 0x00465A70 (memory/heap.cpp, HeapAlloc): cdecl, two words (size,
// flags), `ret`; answers the block.

// 0x005CA4C0, 18 bytes. 0x00465A70 with the size and flags 0; the second
// stack word is never read. Stdcall, `ret 0x8`.
void* NFS_STDCALL Allocate_5ca4c0(unsigned size, unsigned) {
    return ::nfs::memory::GeneralHeap::Allocate(size, 0);
}

}  // namespace nfs::memory

NFS_BIND_CODE(0x005ca4c0, nfs::memory::Allocate_5ca4c0);
NFS_DIAGNOSTIC_CODE(0x005ca4c0, nfs::memory::Allocate_5ca4c0);
