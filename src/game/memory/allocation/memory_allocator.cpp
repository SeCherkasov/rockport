#include "game/memory/heap/general_heap.h"
#include "game/memory/allocation/memory_allocator.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/memory/allocation/heap.h"
#include "game/runtime/exit_registry.h"
#include "game/memory/original_data/objects.h"
#include "game/runtime/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/video/original_data/objects.h"

namespace nfs::memory {
constinit MemoryAllocator persistentMemoryAllocator{};

namespace {
constinit MemoryAllocator* volatile publishedPersistentAllocator = nullptr;

MemoryAllocator& SharedAllocatorStorage() {
    return *reinterpret_cast<MemoryAllocator*>(NFS_AT(bss_00910EE8));
}

void DestroySharedAllocator() {
    SharedAllocatorStorage().Destroy();
}

void DestroyPersistentAllocator() {
    MemoryAllocator::Persistent().Destroy();
}

int InitializeSharedAllocator() {
    SharedAllocatorStorage().Initialize();
    return runtime::ExitRegistry::RegisterAtExit(&DestroySharedAllocator);
}

int InitializePersistentAllocator() {
    MemoryAllocator::Persistent().Initialize();
    return runtime::ExitRegistry::RegisterAtExit(&DestroyPersistentAllocator);
}

// Publication has its own startup table slots, after each initialization.
void PublishSharedAllocator() {
    SharedAllocatorPublication() = &SharedAllocatorStorage();
}

void PublishPersistentAllocator() {
    publishedPersistentAllocator = &MemoryAllocator::Persistent();
}

}  // namespace

void MemoryAllocator::Initialize() {
    auto* const fields = static_cast<volatile MemoryAllocator*>(this);
    fields->vtable = NFS_AT(rdata_008942F0);
    fields->referenceCount = 1u;
    fields->poolIndex = 0u;
}

void MemoryAllocator::Destroy() {
    static_cast<volatile MemoryAllocator*>(this)->vtable = NFS_AT(rdata_00894238);
}

unsigned MemoryAllocator::AddReference() {
    auto* const fields = static_cast<volatile MemoryAllocator*>(this);
    const unsigned count = fields->referenceCount + 1u;
    fields->referenceCount = count;
    return count;
}

unsigned MemoryAllocator::ReleaseReference() {
    auto* const fields = static_cast<volatile MemoryAllocator*>(this);
    const unsigned remaining = fields->referenceCount - 1u;
    fields->referenceCount = remaining;
    if (remaining != 0u && (remaining & 0x80000000u) == 0u) {
        return remaining;
    }
    const unsigned table = fields->vtable;
    using DeleteCallback = void* NFS_THISCALL(void*, unsigned);
    auto* const destroy =
        *reinterpret_cast<DeleteCallback* const volatile*>(table + 0x10u);
    destroy(this, 1u);
    return 0u;
}

void* MemoryAllocator::Allocate(const unsigned& bytes,
                                const MemoryAllocationOption* options) {
    unsigned flags = kHeapFromBottom;
    for (auto* option = static_cast<const volatile MemoryAllocationOption*>(options);
         option != nullptr; option = option->next) {
        switch (option->kind) {
            case 2u:
                flags |= (option->value & 0x1ffcu) << 6u;
                break;
            case 3u:
                flags |= (option->value & 0x1ffcu) << 17u;
                break;
            case 4u:
                flags &= ~kHeapFromBottom;
                break;
            default:
                break;
        }
    }
    const unsigned size = static_cast<const volatile unsigned&>(bytes);
    return GeneralHeap::AllocateNamed(size, nullptr, nullptr, flags);
}

void MemoryAllocator::Free(void* block) {
    GeneralHeap::Free(block);
}

}  // namespace nfs::memory

NFS_BIND_CODE(0x00884c30, nfs::memory::InitializeSharedAllocator);
NFS_DIAGNOSTIC_CODE(0x00884c30, nfs::memory::InitializeSharedAllocator);
NFS_BIND_CODE(0x00884c50, nfs::memory::PublishSharedAllocator);
NFS_DIAGNOSTIC_CODE(0x00884c50, nfs::memory::PublishSharedAllocator);
NFS_BIND_CODE(0x00884c60, nfs::memory::InitializePersistentAllocator);
NFS_DIAGNOSTIC_CODE(0x00884c60, nfs::memory::InitializePersistentAllocator);
NFS_BIND_CODE(0x00884c80, nfs::memory::PublishPersistentAllocator);
NFS_DIAGNOSTIC_CODE(0x00884c80, nfs::memory::PublishPersistentAllocator);
NFS_BIND_CODE(0x0088dfd0, nfs::memory::DestroySharedAllocator);
NFS_DIAGNOSTIC_CODE(0x0088dfd0, nfs::memory::DestroySharedAllocator);
NFS_BIND_CODE(0x0088dfe0, nfs::memory::DestroyPersistentAllocator);
NFS_DIAGNOSTIC_CODE(0x0088dfe0, nfs::memory::DestroyPersistentAllocator);
