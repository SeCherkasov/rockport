#include "game/world/streaming/track_streamer_memory.h"
#include "game/world/roads/trackstreamer.h"
#include "game/memory/allocation/heap.h"
#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "game/world/original_data/objects.h"

namespace nfs::world {
namespace {
// One ownership unit: heap payload, its byte range and its runtime manager.
struct __attribute__((may_alias)) PoolStorage {
    void* memory;
    unsigned bytes;
    unsigned usedBytes;
    TSMemoryPool* manager;
};
static_assert(sizeof(PoolStorage) == 0x10);
static_assert(offsetof(PoolStorage, manager) == 0x0c);
static_assert(offsetof(TrackStreamer, field_838) == 0x838);
static_assert(offsetof(TrackStreamer, field_83c) == 0x83c);
static_assert(offsetof(TrackStreamer, field_844) == 0x844);
volatile PoolStorage& Storage(TrackStreamer& owner) {
    return *reinterpret_cast<volatile PoolStorage*>(&owner.field_838);
}
struct PoolConstruction {
    TrackStreamer* owner;
    volatile unsigned* allocationCell;
    TSMemoryPool* result = nullptr;
    volatile bool ownsAllocation = false;
};
void ReleaseUnconstructedManager(void* payload) {
    auto& build = *static_cast<PoolConstruction*>(payload);
    if (!build.ownsAllocation) return;
    build.ownsAllocation = false;
    // 8805F0 reads the caller's overwritten first formal after unwinding.
    // Its extra name/zero words are unused by the accepted 652B40 release.
    memory::runtime::Release(reinterpret_cast<void*>(*build.allocationCell));
}
void ConstructMemoryPool(void* payload) {
    auto& build = *static_cast<PoolConstruction*>(payload);
    auto& storage = Storage(*build.owner);
    const unsigned bytes = *build.allocationCell;
    storage.bytes = bytes;
    storage.memory = memory::HeapAlloc(bytes, 0x2000u);
    auto* const allocation = static_cast<TSMemoryPool*>(
        memory::runtime::Allocate(sizeof(TSMemoryPool)));
    *build.allocationCell = reinterpret_cast<unsigned>(allocation);
    build.ownsAllocation = true;
    TSMemoryPool* result = nullptr;
    if (allocation != nullptr) {
        const unsigned currentBytes = storage.bytes;
        void* const currentMemory = storage.memory;
        result = InitializeStreamingMemoryPool(allocation, currentMemory,
            currentBytes, reinterpret_cast<const char*>(NFS_AT(rdata_008B2B00)), 7u);
    }
    storage.manager = result;
    build.result = result;
    build.ownsAllocation = false;
}
} // namespace

TSMemoryPool* TrackStreamer::InitializeMemoryPool(volatile unsigned& actualBytes) {
    PoolConstruction build{this, &actualBytes};
    platform::RunWithRuntimeCleanup(ConstructMemoryPool,
                                    ReleaseUnconstructedManager, &build);
    return build.result;
}
void TrackStreamer::ReleaseMemoryPool() {
    auto& storage = Storage(*this);
    if (storage.memory == nullptr) return;
    TSMemoryPool* const manager = storage.manager;
    if (manager != nullptr) {
        manager->Destroy();
        memory::runtime::Release(manager);
    }
    // The native reload precedes the manager clear, even when fields alias.
    void* const currentMemory = storage.memory;
    storage.manager = nullptr;
    memory::HeapFree(currentMemory);
    storage.memory = nullptr;
    storage.bytes = 0;
}
__attribute__((noipa)) TSMemoryPool* InitializeTrackStreamerMemoryIncoming(
    TrackStreamer* owner, volatile unsigned* actualBytes) {
    return owner->InitializeMemoryPool(*actualBytes);
}
// Original S+4 must remain the allocation/unwind scratch, not a copied value.
__attribute__((naked)) TSMemoryPool* NFS_THISCALL InitializeTrackStreamerMemory(
    TrackStreamer*, unsigned) {
    __asm__ volatile(
        "pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%ebp, -8\n\t"
        "movl %%esp, %%ebp\n\t.cfi_def_cfa_register %%ebp\n\t"
        "andl $-16, %%esp\n\tsubl $8, %%esp\n\t"
        "leal 8(%%ebp), %%eax\n\tpushl %%eax\n\tpushl %%ecx\n\t"
        "call %P[initialize]\n\taddl $8, %%esp\n\tleave\n\t"
        ".cfi_restore %%ebp\n\t.cfi_def_cfa %%esp, 4\n\tret $4\n\t"
        : : [initialize] "i"(&InitializeTrackStreamerMemoryIncoming) : "memory");
}
void NFS_THISCALL ReleaseTrackStreamerMemory(TrackStreamer* owner) {
    owner->ReleaseMemoryPool();
}
} // namespace nfs::world
NFS_BIND_CODE(0x0072d9c0, nfs::world::InitializeTrackStreamerMemory);
NFS_DIAGNOSTIC_CODE(0x0072d9c0, nfs::world::InitializeTrackStreamerMemory);
NFS_BIND_CODE(0x0072e830, nfs::world::ReleaseTrackStreamerMemory);
NFS_DIAGNOSTIC_CODE(0x0072e830, nfs::world::ReleaseTrackStreamerMemory);
