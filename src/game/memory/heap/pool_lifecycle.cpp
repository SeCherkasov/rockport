#include "game/memory/heap/pool.h"
#include "game/memory/runtime_memory.h"
#include <new>

namespace nfs::memory {

void HeapPool::Initialize(void* base, unsigned size, const char* label) {
    ::new (this) HeapPool;
    free_next = &free_next;
    free_prev = &free_next;
    list_next = reinterpret_cast<HeapBlock*>(&list_next);
    list_prev = reinterpret_cast<HeapBlock*>(&list_next);
    chunks_next = reinterpret_cast<HeapChunk*>(&chunks_next);
    chunks_prev = reinterpret_cast<HeapChunk*>(&chunks_next);
    range_base = reinterpret_cast<unsigned>(base);
    range_size = size;
    alloc_count = 0;
    allocations = 0;
    total = 0;
    used = 0;
    peak_used = 0;
    free = 0;
    free_at_peak = 0;
    thread::SystemMutex::Initialize(&mutex);
    debug_fill = 1;
    tracing = 1;
    name = label;
    // 463f00 is an empty retail annotation hook.
    const char* const again = name;
    total += size;
    AddFreeMemory(base, size, again);
}

void HeapPool::Close() {
    if (alloc_count > 0) {
        PrintAllocationsByAddress(0, 0x7fffffff);
        asm volatile("int3");
    }
    const auto* const ring = reinterpret_cast<HeapChunk*>(&chunks_next);
    while (chunks_next != ring) {
        HeapChunk* const node = chunks_next;
        auto* const prev = static_cast<HeapChunk*>(node->prev);
        auto* const next = static_cast<HeapChunk*>(node->next);
        prev->next = next;
        next->prev = prev;
        // 463da0 releases precisely the pointer at node+8 through 7c7250.
        runtime::Release(node->data);
        runtime::Release(node);
    }
    thread::SystemMutex::Destroy(&mutex);
}

}  // namespace nfs::memory
