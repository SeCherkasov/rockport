#pragma once

#include <cstddef>

namespace nfs::platform {
// Shared by native callers and the remaining imported ABI entries.
void* CreateHeap(bool serialized);
void* AllocateHeap(void* heap, unsigned flags, std::size_t size);
bool FreeHeap(void* heap, void* block);
std::size_t HeapAllocationSize(void* heap, const void* block);
void* ResizeHeap(void* heap, unsigned flags, void* block, std::size_t size);
}  // namespace nfs::platform
