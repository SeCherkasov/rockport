#pragma once

#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::memory {

struct Allocator;
using AllocatorAllocFn = void* NFS_THISCALL(Allocator* self, unsigned size,
                                          const char* tag);
using AllocatorFreeFn = void NFS_THISCALL(Allocator* self, void* block,
                                         unsigned size, const char* tag);

// Native callback table; selected implementations also have a deleting slot8.
struct AllocatorVtable {
    AllocatorAllocFn* alloc;
    AllocatorFreeFn* free;
};
static_assert(sizeof(AllocatorVtable) == 8);

struct Allocator {
    const AllocatorVtable* vtable;

    void* Allocate(unsigned size, const char* tag);
    void Free(void* block, unsigned size, const char* tag);
};
static_assert(sizeof(Allocator) == 4);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern Allocator* currentAttributeAllocator __asm__("currentAttributeAllocator");
#endif

inline Allocator*& CurrentAttributeAllocatorSlot() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return currentAttributeAllocator;
#else
    return *reinterpret_cast<Allocator**>(0x008f7ea8u);
#endif
}

class AttributeAllocation {
public:
    // Attrib-wide running bytes and high-water mark. Snapshot both words
    // before publication; unsigned subtraction and addition wrap at 32 bits.
    static unsigned AdjustAccountedBytes(unsigned size, unsigned char adding);
    static unsigned AccountedBytes();
    static unsigned PeakAccountedBytes();
    static Allocator* Current();
    // Flush deferred destruction under the outgoing allocator before swapping.
    static Allocator* SetCurrent(Allocator* allocator);
    static void* Allocate(unsigned size, const char* tag);
    static void Free(void* block, unsigned size, const char* tag);
    static void* AllocateAccounted(unsigned size);
    static void FreeAccounted(void* block, unsigned size);
    // Untagged entries snapshot both accounting counters before publication.
    static void* AllocateCounted(unsigned size);
    // A null block must not read the borrowed owner or its descriptor.
    static void FreeDescribedBlock(const void* owner, void* block);
};

// Compatibility for existing typed consumers and address entries.
inline void* Alloc(unsigned size, const char* tag) {
    return AttributeAllocation::Allocate(size, tag);
}
inline void Free(void* block, unsigned size, const char* tag) {
    AttributeAllocation::Free(block, size, tag);
}
Allocator* SetCurrentAllocator(Allocator* allocator);

}  // namespace nfs::memory
