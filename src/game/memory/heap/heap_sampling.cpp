#include "game/memory/heap/general_heap.h"

#include "core/hook.h"
#include "game/time/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::memory {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// Keep the second counter read after the heap query and first publication.
void GeneralHeap::SampleCounters() {
    NFS_OBJ(bss_00925884) = LargestFreeBlock(0);
    Global<unsigned>(NFS_AT(bss_00925888)) = Global<unsigned>(NFS_AT(realTimeTicks));
}

}  // namespace nfs::memory

NFS_BIND_CODE(0x0064b0e0, nfs::memory::GeneralHeap::SampleCounters);
NFS_DIAGNOSTIC_CODE(0x0064b0e0, nfs::memory::GeneralHeap::SampleCounters);
