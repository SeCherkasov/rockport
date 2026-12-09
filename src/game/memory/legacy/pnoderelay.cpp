#include "game/memory/pools/pooled_list_nodes.h"
#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// A relay in front of bPNode::Malloc.

namespace nfs::memory {

// 0x00445200, 5 bytes. Nothing in the image refers to it. A bare jump to
// bPNode::Malloc (0x00466410, cdecl, no arguments, answers the node).
// Cdecl, bare `ret` through the tail jump.

void* PNodeMalloc_445200() {
    return ::nfs::memory::PooledListNodes::Allocate();
}

}  // namespace nfs::memory

NFS_BIND_CODE(0x00445200, nfs::memory::PNodeMalloc_445200);
NFS_DIAGNOSTIC_CODE(0x00445200, nfs::memory::PNodeMalloc_445200);
