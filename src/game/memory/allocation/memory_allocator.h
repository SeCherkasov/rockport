#pragma once

#include <cstddef>

namespace nfs::memory {

struct __attribute__((may_alias)) MemoryAllocationOption {
    unsigned kind;
    unsigned value;
    const MemoryAllocationOption* next;
};
static_assert(sizeof(MemoryAllocationOption) == 0x0c);
static_assert(offsetof(MemoryAllocationOption, value) == 4);
static_assert(offsetof(MemoryAllocationOption, next) == 8);

// Reference-counted allocator interface used by the library memory callbacks.
// Allocation itself uses the shared game heap. The persistent pool publishes its index here.
struct __attribute__((may_alias)) MemoryAllocator {
    union { unsigned vtable; unsigned field_0; };
    union { unsigned referenceCount; unsigned field_4; };
    union { unsigned poolIndex; unsigned field_8; };

    static MemoryAllocator& Persistent();

    void Initialize();
    void Destroy();
    unsigned AddReference();
    unsigned ReleaseReference();

    // The byte count is captured after walking the option chain.
    static void* Allocate(const unsigned& bytes,
                          const MemoryAllocationOption* options);
    static void Free(void* block);
};
static_assert(sizeof(MemoryAllocator) == 0x0c);
static_assert(offsetof(MemoryAllocator, vtable) == 0);
static_assert(offsetof(MemoryAllocator, referenceCount) == 4);
static_assert(offsetof(MemoryAllocator, poolIndex) == 8);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern MemoryAllocator persistentMemoryAllocator;
#endif

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern MemoryAllocator* publishedSharedAllocator __asm__("publishedSharedAllocator");
#endif

inline MemoryAllocator*& SharedAllocatorPublication() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return publishedSharedAllocator;
#else
    return *reinterpret_cast<MemoryAllocator**>(0x00910ef4u);
#endif
}

inline MemoryAllocator& MemoryAllocator::Persistent() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return persistentMemoryAllocator;
#else
    return *reinterpret_cast<MemoryAllocator*>(0x00910ed4u);
#endif
}

}  // namespace nfs::memory
