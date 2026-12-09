#include "game/memory/heap/general_heap.h"
#include "game/memory/pools/slotpool_manager.h"

#include <new>

#include "core/hook.h"
#include "core/original.h"
#include "game/memory/allocation/heap.h"
#include "game/runtime/exit_registry.h"
#include "core/original_data/shared/objects.h"

namespace nfs::memory {

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern SlotPoolManager slotPoolManagerInstance __asm__("slotPoolManagerInstance");
#endif

SlotPoolManager* SlotPoolManager::Construct(void* storage) {
    auto* const manager = ::new (storage) SlotPoolManager;
    manager->pools.next = &manager->pools;
    manager->pools.previous = &manager->pools;
    manager->trackingMode = 1;
    return manager;
}

SlotPoolManager& SlotPoolManager::Current() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return slotPoolManagerInstance;
#else
    return *reinterpret_cast<SlotPoolManager*>(NFS_AT(bss_00910EF8));
#endif
}

PoolLink* SlotPoolManager::ResetTracking() {
    // The original compared the sentinel with itself before publishing the
    // reset. Its node-release loop is unreachable.
    volatile SlotPoolManager& state = *this;
    state.trackingMode = 0;
    state.pools.next = &pools;
    state.pools.previous = &pools;
    return &pools;
}

PoolLink* NFS_THISCALL ResetSlotPoolManagerTracking(SlotPoolManager* manager) {
    return manager->ResetTracking();
}

void ReleaseSharedSlotPoolManager() {
    SlotPoolManager::Current().ResetTracking();
}

// Startup slot 0x008EA160 constructs the manager at its fixed address.
int InitializeSharedSlotPoolManager() {
    SlotPoolManager::Construct(&SlotPoolManager::Current());
    return runtime::ExitRegistry::RegisterAtExit(ReleaseSharedSlotPoolManager);
}

void SlotPoolManager::DestroyCurrent(void* pool) {
    Current().Destroy(static_cast<SlotPool*>(pool));
}

void SlotPoolManager::Track(SlotPool* pool) {
    if (trackingMode != 1u) return;
    PoolLink* const tail = pools.previous;
    tail->next = &pool->objects.tracking;
    pools.previous = &pool->objects.tracking;
    pool->objects.tracking.previous = tail;
    pool->objects.tracking.next = &pools;
}

SlotPool* SlotPoolManager::Create(unsigned stride, unsigned count, unsigned tag, unsigned flags) {
    SlotPool* const pool = SlotPool::Create((stride + 3u) & ~3u, count, tag, flags);
    if (pool == nullptr) return nullptr;
    Track(pool);
    return pool;
}

void SlotPoolManager::Destroy(SlotPool* pool) {
    if (pool == nullptr) return;
    if (trackingMode != 0) {
        PoolLink* const next = pool->objects.tracking.next;
        PoolLink* const previous = pool->objects.tracking.previous;
        previous->next = next;
        next->previous = previous;
    }
    if ((static_cast<unsigned char>(pool->objects.flags) & 8u) != 0 && pool->objects.count > 0) {
        // 466119 calls the allocated-slot query and discards its result.
        pool->AllocatedSlot(0);
    }
    SlotPool* block = pool;
    while (block != nullptr) {
        SlotPool* const next = block->objects.nextBlock;
        GeneralHeap::Free(block);
        block = next;
    }
}

void* NFS_THISCALL SlotPoolManager_SlotPoolManager(void* self) {
    return SlotPoolManager::Construct(self);
}
void* NFS_THISCALL SlotPoolManager_NewSlotPool(void* self, unsigned stride, unsigned count,
                                             unsigned tag, unsigned flags) {
    return static_cast<SlotPoolManager*>(self)->Create(stride, count, tag, flags);
}
void NFS_THISCALL SlotPoolManager_DeleteSlotPool(int* self, void* pool) {
    reinterpret_cast<SlotPoolManager*>(self)->Destroy(static_cast<SlotPool*>(pool));
}

// 0x00466330: one cdecl stack word, fixed receiver in ECX, native callee
// pops that word. Keep the physical EAX result, even on the null path.
unsigned SlotPoolManager::DestroyCurrentNative(void*) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "andl $-16,%%esp\n\tsubl $12,%%esp\n\t"
        "movl 8(%%ebp),%%edx\n\tpushl %%edx\n\t"
        "movl $" NFS_ASM_AT(slotPoolManagerInstance, +0x0, 0x00910ef8) ",%%ecx\n\tmovl $%c[entry],%%eax\n\tcall *%%eax\n\t"
        "leave\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret"
        : : [entry] "i"(&SlotPoolManager_DeleteSlotPool)
        : "eax", "ecx", "edx", "cc", "memory");
}

void* OpenNamedPool_4662e0(unsigned stride, unsigned count, const char* name, unsigned flags) {
    return SlotPoolManager::Current().Create(stride, count, reinterpret_cast<unsigned>(name), flags);
}

}  // namespace nfs::memory

NFS_BIND_CODE(0x00464d30, nfs::memory::SlotPoolManager_SlotPoolManager);
NFS_DIAGNOSTIC_CODE(0x00464d30, nfs::memory::SlotPoolManager_SlotPoolManager);
NFS_BIND_CODE(0x004660a0, nfs::memory::SlotPoolManager_NewSlotPool);
NFS_DIAGNOSTIC_CODE(0x004660a0, nfs::memory::SlotPoolManager_NewSlotPool);
NFS_BIND_CODE(0x004660f0, nfs::memory::SlotPoolManager_DeleteSlotPool);
NFS_DIAGNOSTIC_CODE(0x004660f0, nfs::memory::SlotPoolManager_DeleteSlotPool);
NFS_BIND_CODE(0x004662e0, nfs::memory::OpenNamedPool_4662e0);
NFS_DIAGNOSTIC_CODE(0x004662e0, nfs::memory::OpenNamedPool_4662e0);
NFS_BIND_CODE(0x00466330, nfs::memory::SlotPoolManager::DestroyCurrentNative);
NFS_DIAGNOSTIC_CODE(0x00466330, nfs::memory::SlotPoolManager::DestroyCurrentNative);

NFS_BIND_CODE(0x00464d50, nfs::memory::ResetSlotPoolManagerTracking);
NFS_DIAGNOSTIC_CODE(0x00464d50, nfs::memory::ResetSlotPoolManagerTracking);
NFS_BIND_CODE(0x00884c10, nfs::memory::InitializeSharedSlotPoolManager);
NFS_DIAGNOSTIC_CODE(0x00884c10, nfs::memory::InitializeSharedSlotPoolManager);
NFS_BIND_CODE(0x0088e000, nfs::memory::ReleaseSharedSlotPoolManager);
NFS_DIAGNOSTIC_CODE(0x0088e000, nfs::memory::ReleaseSharedSlotPoolManager);
