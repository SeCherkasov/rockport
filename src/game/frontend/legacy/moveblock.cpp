#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::memory {
void HeapFree(void* block);
void* HeapAlloc(unsigned size, unsigned flags);
}  // namespace nfs::memory



// MoveBlock, zFEng.obj.

namespace nfs::frontend {
// 0x005C56B0, 56 bytes. Moves a block into a fresh heap block of the given
// size: Heap_Alloc (0x00465A70, cdecl, flags 0), a copy of that many bytes
// in words then bytes (one `rep movsd` and one `rep movsb`), Heap_Free
// (0x004655F0, cdecl) of the old block, and the new block answered.
// cdecl, bare `ret`.
using HeapAlloc5c56b0Fn = void*(unsigned size, unsigned flags);
using HeapFree5c56b0Fn = void(void* block);

void* MoveBlock_5c56b0(void* old, unsigned size) {
    void* const block = ::nfs::Named<HeapAlloc5c56b0Fn>(&::nfs::memory::HeapAlloc)(size, 0);
    ::nfs::CopyBlock(block, old, size);
    ::nfs::Named<HeapFree5c56b0Fn>(&::nfs::memory::HeapFree)(old);
    return block;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005c56b0, nfs::frontend::MoveBlock_5c56b0);
NFS_DIAGNOSTIC_CODE(0x005c56b0, nfs::frontend::MoveBlock_5c56b0);
