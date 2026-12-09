#include "game/memory/allocation/attribute_allocators.h"

#include "game/attrib/database/database.h"
#include "game/memory/heap/general_heap.h"
#include "game/memory/pools/fast_memory.h"
#include "game/attrib/original_data/objects.h"

namespace nfs::memory {
namespace {
using AccountingWord = unsigned __attribute__((may_alias));
using DescriptorSize = unsigned short __attribute__((may_alias));
typedef const void* DescriptorPointer __attribute__((may_alias));

unsigned DescribedBlockSize(const void* owner) {
    const auto* const owner_bytes = static_cast<const unsigned char*>(owner);
    const void* const descriptor =
        *reinterpret_cast<DescriptorPointer const volatile*>(owner_bytes + 8);
    const auto* const descriptor_bytes =
        static_cast<const unsigned char*>(descriptor);
    return *reinterpret_cast<const volatile DescriptorSize*>(
        descriptor_bytes + 0x2c);
}

unsigned Align16(unsigned size) {
    return (size + 15u) & ~15u;
}
}  // namespace

unsigned AttributeAllocation::AdjustAccountedBytes(unsigned size, unsigned char adding) {
    auto* const inUse = reinterpret_cast<volatile AccountingWord*>(
        NFS_AT_INT(data_0090DCD4));
    auto* const peak = reinterpret_cast<volatile AccountingWord*>(
        NFS_AT_INT(data_0090DCD0));
    const unsigned previous = *inUse;
    const unsigned previousPeak = *peak;
    const unsigned total = adding != 0 ? previous + size : previous - size;
    *inUse = total;
    if (total > previousPeak) *peak = total;
    return total;
}

unsigned AttributeAllocation::AccountedBytes() {
    return *reinterpret_cast<const volatile AccountingWord*>(NFS_AT_INT(data_0090DCD4));
}

unsigned AttributeAllocation::PeakAccountedBytes() {
    return *reinterpret_cast<const volatile AccountingWord*>(NFS_AT_INT(data_0090DCD0));
}

void* Allocator::Allocate(unsigned size, const char* tag) {
    return vtable->alloc(this, size, tag);
}

void Allocator::Free(void* block, unsigned size, const char* tag) {
    vtable->free(this, block, size, tag);
}

void* DefaultAttributeAllocator::Allocate(unsigned size, const char* tag) {
    return FastMem::Global().Allocate(size, tag);
}

void DefaultAttributeAllocator::Free(void* block, unsigned size, const char* tag) {
    FastMem::Global().Free(block, size, tag);
}

void* BottomUpAttributeAllocator::Allocate(unsigned size, const char* tag) {
    if (size <= kSmallLimit) {
        return FastMem::Global().Allocate(size, tag);
    }
    return GeneralHeap::Allocate(size, kHeapFromBottom);
}

void BottomUpAttributeAllocator::Free(void* block, unsigned size, const char* tag) {
    if (size <= kSmallLimit) {
        FastMem::Global().Free(block, size, tag);
        return;
    }
    GeneralHeap::Free(block);
}

void* CountingAllocator::Allocate(unsigned size, const char*) {
    const unsigned rounded = Align16(size);
    ++alloc_count;
    alloc_bytes += rounded;
    return GeneralHeap::Allocate(rounded, heap_flags & 0xf);
}

void CountingAllocator::Free(void* block, unsigned size, const char*) {
    ++free_count;
    free_bytes += Align16(size);
    GeneralHeap::Free(block);
}

void* LinearAllocator::Allocate(unsigned size, const char*) {
    const unsigned rounded = Align16(size);
    ++alloc_count;
    alloc_bytes += rounded;
    unsigned char* const block = cursor;
    // Borrowed storage: no capacity gate and no zeroing in the native contract.
    cursor = block + rounded;
    remaining -= rounded;
    return block;
}

void LinearAllocator::Free(void*, unsigned size, const char*) {
    const unsigned rounded = Align16(size);
    ++free_count;
    free_bytes += rounded;
    // Returning budget does not rewind the bump cursor.
    remaining += rounded;
}

Allocator* AttributeAllocation::Current() {
    return CurrentAttributeAllocatorSlot();
}

Allocator* AttributeAllocation::SetCurrent(Allocator* allocator) {
    attrib::CurrentDatabase()->Flush();
    Allocator* const previous = CurrentAttributeAllocatorSlot();
    CurrentAttributeAllocatorSlot() = allocator;
    return previous;
}

void* AttributeAllocation::Allocate(unsigned size, const char* tag) {
    Allocator* const allocator = Current();
    return allocator->Allocate(size, tag);
}

void AttributeAllocation::Free(void* block, unsigned size, const char* tag) {
    Allocator* const allocator = Current();
    allocator->Free(block, size, tag);
}

void* AttributeAllocation::AllocateAccounted(unsigned size) {
    AdjustAccountedBytes(size, 1);
    if (size == 0) {
        return nullptr;
    }
    return Allocate(size, nullptr);
}

void AttributeAllocation::FreeAccounted(void* block, unsigned size) {
    AdjustAccountedBytes(size, 0);
    if (block == nullptr || size == 0) {
        return;
    }
    Free(block, size, nullptr);
}

void* AttributeAllocation::AllocateCounted(unsigned size) {
    AdjustAccountedBytes(size, 1);
    if (size == 0) {
        return nullptr;
    }
    return Allocate(size, nullptr);
}

void AttributeAllocation::FreeDescribedBlock(const void* owner, void* block) {
    if (block == nullptr) {
        return;
    }
    const unsigned size = DescribedBlockSize(owner);
    AdjustAccountedBytes(size, 0);
    if (size != 0) {
        Free(block, size, nullptr);
    }
}

}  // namespace nfs::memory
