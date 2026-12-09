#include "platform/heap.h"

#ifdef _WIN32
#include <windows.h>
#else
#include <cstdlib>
#include <cstring>
#include <limits>
#include <malloc.h>
#endif

namespace nfs::platform {
#ifndef _WIN32
namespace {
struct alignas(16) Allocation {
    std::size_t size;
};
constexpr unsigned kZeroMemory = 8;
constexpr unsigned kInPlaceOnly = 16;
}
#endif

void* CreateHeap(bool serialized) {
#ifdef _WIN32
    return ::HeapCreate(serialized ? 0 : HEAP_NO_SERIALIZE, 0x1000, 0);
#else
    (void)serialized;
    return reinterpret_cast<void*>(1);
#endif
}

void* AllocateHeap(void* heap, unsigned flags, std::size_t size) {
#ifdef _WIN32
    return ::HeapAlloc(heap, flags, size);
#else
    (void)heap;
    if (size > std::numeric_limits<std::size_t>::max() - sizeof(Allocation))
        return nullptr;
    auto* allocation = static_cast<Allocation*>(std::malloc(sizeof(Allocation) + size));
    if (!allocation) return nullptr;
    allocation->size = size;
    if (flags & kZeroMemory) std::memset(allocation + 1, 0, size);
    return allocation + 1;
#endif
}

bool FreeHeap(void* heap, void* block) {
#ifdef _WIN32
    return !block || ::HeapFree(heap, 0, block) != 0;
#else
    (void)heap;
    if (block) std::free(static_cast<Allocation*>(block) - 1);
    return true;
#endif
}

std::size_t HeapAllocationSize(void* heap, const void* block) {
#ifdef _WIN32
    return ::HeapSize(heap, 0, block);
#else
    (void)heap;
    return block ? (static_cast<const Allocation*>(block) - 1)->size :
        std::numeric_limits<std::size_t>::max();
#endif
}

void* ResizeHeap(void* heap, unsigned flags, void* block, std::size_t size) {
#ifdef _WIN32
    return ::HeapReAlloc(heap, flags, block, size);
#else
    if (!block) return AllocateHeap(heap, flags, size);
    if (size > std::numeric_limits<std::size_t>::max() - sizeof(Allocation))
        return nullptr;
    auto* allocation = static_cast<Allocation*>(block) - 1;
    const auto previous = allocation->size;
    if (flags & kInPlaceOnly) {
        // realloc may move even when growing only slightly. Never use it for
        // _expand: failure must leave both address and allocation unchanged.
        if (size > malloc_usable_size(allocation) - sizeof(Allocation)) return nullptr;
    } else {
        auto* resized = static_cast<Allocation*>(std::realloc(allocation, sizeof(Allocation) + size));
        if (!resized) return nullptr;
        allocation = resized;
    }
    allocation->size = size;
    if ((flags & kZeroMemory) && size > previous)
        std::memset(reinterpret_cast<char*>(allocation + 1) + previous, 0, size - previous);
    return allocation + 1;
#endif
}
}  // namespace nfs::platform
