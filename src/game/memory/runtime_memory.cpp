#include "game/memory/runtime_memory.h"
#include "game/memory/allocation/failure_policy.h"

#include "core/hook.h"
#include "platform/heap.h"

#include <cstring>


namespace nfs::memory::runtime {
namespace {

// Preserve the accepted payload ceiling of the former debug allocator.
constexpr unsigned kMaximumBytes = 0xffffffbcu;

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
constinit void* gRuntimeHeap = nullptr;
#endif

inline void*& HeapSlot() {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    return *reinterpret_cast<void**>(0x009c5318u);
#else
    return gRuntimeHeap;
#endif
}

}  // namespace

void* detail::HeapHandle() { return HeapSlot(); }

bool InitializeHeap(bool serialized) {
    void* const heap = platform::CreateHeap(serialized);
    HeapSlot() = heap;
    return heap != nullptr;
}

void* Allocate(unsigned bytes, bool retry) {
    for (;;) {
        void* block = bytes <= kMaximumBytes
            ? platform::AllocateHeap(HeapSlot(), 0, bytes) : nullptr;
        if (block != nullptr || !retry || AllocationFailurePolicy::RequestRetry(bytes) == 0)
            return block;
    }
}

void* Allocate(unsigned bytes) { return Allocate(bytes, AllocationFailurePolicy::RetriesEnabled()); }

void* AllocateZeroed(unsigned count, unsigned bytes) {
    // The original calloc front multiplies in unsigned 32-bit arithmetic.
    const unsigned total = count * bytes;
    void* block = Allocate(total, AllocationFailurePolicy::RetriesEnabled());
    if (block != nullptr) std::memset(block, 0, total);
    return block;
}

void* Resize(void* block, unsigned bytes, bool mayMove) {
    if (block == nullptr) return Allocate(bytes, AllocationFailurePolicy::RetriesEnabled());
    if (bytes == 0 && mayMove) {
        Release(block);
        return nullptr;
    }
    // Unlike allocation, the original realloc helper rejects overflow before
    // entering the native heap's retry loop.
    if (bytes > 0xffffffdbu) return nullptr;
    for (;;) {
        void* resized = bytes <= kMaximumBytes
            ? platform::ResizeHeap(HeapSlot(), mayMove ? 0 : 16, block, bytes)
            : nullptr;
        if (resized != nullptr || !mayMove || !AllocationFailurePolicy::RetriesEnabled() ||
            AllocationFailurePolicy::RequestRetry(bytes + 0x24u) == 0)
            return resized;
    }
}

void Release(void* block) {
    platform::FreeHeap(HeapSlot(), block);
}

unsigned Size(const void* block) {
    return static_cast<unsigned>(platform::HeapAllocationSize(HeapSlot(), block));
}

}  // namespace nfs::memory::runtime

namespace nfs::memory::runtime {
// Preserve the cdecl integer entry for the remaining native registration.
int InitializeHeapEntry(int single) { return InitializeHeap(single != 0); }
}
NFS_BIND_CODE(0x007cd4b0, nfs::memory::runtime::InitializeHeapEntry);
NFS_DIAGNOSTIC_CODE(0x007cd4b0, nfs::memory::runtime::InitializeHeapEntry);
