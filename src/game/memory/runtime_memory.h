#pragma once

namespace nfs::memory::runtime {

// Create and publish the native heap before runtime allocations begin.
bool InitializeHeap(bool serialized);

// Shared storage for runtime objects and the remaining address-bound callers.
// Pointers name the native heap payload directly; there is no debug header.
void* Allocate(unsigned bytes, bool retry);
void* Allocate(unsigned bytes);
void* AllocateZeroed(unsigned count, unsigned bytes);
void* Resize(void* block, unsigned bytes, bool mayMove);
void Release(void* block);
unsigned Size(const void* block);

namespace detail {
// The deferred small-block release still needs the raw native handle.
void* HeapHandle();
}

}  // namespace nfs::memory::runtime
