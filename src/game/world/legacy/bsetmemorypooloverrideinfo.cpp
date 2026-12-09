#include "core/hook.h"
#include "game/memory/heap/general_heap.h"

namespace nfs::world {

// 0x00460A50. Register the pool override and mark it as pending selection.
void bSetMemoryPoolOverrideInfo(unsigned index, void* value) {
    memory::GeneralHeap::SetPoolOverride(index, static_cast<memory::HeapDelegate*>(value));
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00460a50, nfs::world::bSetMemoryPoolOverrideInfo);
NFS_DIAGNOSTIC_CODE(0x00460a50, nfs::world::bSetMemoryPoolOverrideInfo);
