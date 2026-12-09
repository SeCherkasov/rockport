#include "game/memory/heap/general_heap.h"
#include "game/memory/allocation/memory_allocator.h"

#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::memory {
namespace {
volatile int& SelectedPersistentPoolIndex() {
    static constinit volatile int index = -1;
    return index;
}
} // namespace

void GeneralHeap::InitializePersistentPool(unsigned size) {
    SelectedPersistentPoolIndex() = FindFreePool();
    void* const memory = AllocateNamed(size, nullptr, nullptr, 0);
    const int index = SelectedPersistentPoolIndex();
    // The existing pool registration owns the redirect, storage slot and
    // initialization order. Its callback may change the published index.
    CreatePool(index, reinterpret_cast<unsigned>(memory), size,
               reinterpret_cast<const char*>(NFS_AT(rdata_00894558)));
    auto& allocator = static_cast<volatile MemoryAllocator&>(MemoryAllocator::Persistent());
    allocator.poolIndex = static_cast<unsigned>(SelectedPersistentPoolIndex());
}

unsigned char GeneralHeap::SetTracing(unsigned index, unsigned char enabled) {
    if (enabled != 0) {
        auto* const pool = static_cast<volatile HeapPool*>(ActivePool(index));
        const unsigned char previous = pool->tracing;
        pool->tracing = enabled;
        return previous;
    }

    // The native disable path drains a small allocation from this pool before
    // it publishes the new tracing byte. Keep the pool lookup after allocation.
    void* const allocation = AllocateNamed(
        0x10u, nullptr, nullptr, (index & 0xfu) | kHeapFromBottom);
    auto* const pool = static_cast<volatile HeapPool*>(ActivePool(index));
    const unsigned char previous = pool->tracing;
    pool->tracing = 0;
    Free(allocation);
    return previous;
}
} // namespace nfs::memory

NFS_BIND_CODE(0x00466140, nfs::memory::GeneralHeap::SetTracing);
NFS_DIAGNOSTIC_CODE(0x00466140, nfs::memory::GeneralHeap::SetTracing);
NFS_BIND_CODE(0x00466200, nfs::memory::GeneralHeap::InitializePersistentPool);
NFS_DIAGNOSTIC_CODE(0x00466200, nfs::memory::GeneralHeap::InitializePersistentPool);
