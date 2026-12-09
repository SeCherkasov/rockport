#pragma once

#include "game/memory/legacy/memory.h"

namespace nfs::memory {

// Both strategies ignore the native callback receiver, including null.
struct DefaultAttributeAllocator : Allocator {
    static void* Allocate(unsigned size, const char* tag);
    static void Free(void* block, unsigned size, const char* tag);
};
struct BottomUpAttributeAllocator : Allocator {
    static void* Allocate(unsigned size, const char* tag);
    static void Free(void* block, unsigned size, const char* tag);
};

struct AttributeAllocatorStats : Allocator {
    unsigned magic;
    unsigned alloc_count;
    unsigned alloc_bytes;
    unsigned free_count;
    unsigned free_bytes;
};
static_assert(sizeof(AttributeAllocatorStats) == 0x18);

struct CountingAllocator : AttributeAllocatorStats {
    unsigned heap_flags;

    void* Allocate(unsigned size, const char* tag);
    void Free(void* block, unsigned size, const char* tag);

    // Native deleting slot: receiver in ECX, one flag word, full self result.
    static void NFS_THISCALL Destroy(CountingAllocator* self) __attribute__((noipa));
    static CountingAllocator* NFS_THISCALL Delete(CountingAllocator* self, unsigned flags)
        __attribute__((naked, noipa));

private:
    static CountingAllocator* DeleteIncoming(
        CountingAllocator* self, const volatile unsigned char* flags)
        __attribute__((noipa, force_align_arg_pointer));
};
static_assert(sizeof(CountingAllocator) == 0x1c);

// The backing region is borrowed; freeing an allocation only restores budget.
struct LinearAllocator : AttributeAllocatorStats {
    unsigned char* cursor;
    unsigned remaining;
    unsigned unknown_20;

    void* Allocate(unsigned size, const char* tag);
    void Free(void* block, unsigned size, const char* tag);

    // Native deleting slot: receiver in ECX, one flag word, full self result.
    static void NFS_THISCALL Destroy(LinearAllocator* self) __attribute__((noipa));
    static LinearAllocator* NFS_THISCALL Delete(LinearAllocator* self, unsigned flags)
        __attribute__((naked, noipa));

private:
    static LinearAllocator* DeleteIncoming(
        LinearAllocator* self, const volatile unsigned char* flags)
        __attribute__((noipa, force_align_arg_pointer));
};
static_assert(sizeof(LinearAllocator) == 0x24);

}  // namespace nfs::memory
