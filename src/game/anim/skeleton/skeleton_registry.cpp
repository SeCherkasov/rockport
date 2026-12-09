#include "game/memory/pools/slotpool.h"
#include "game/memory/pools/slotpool_manager.h"
#include "game/anim/skeleton/skeleton.h"
#include "core/original.h"
#include "core/hook.h"
#include "game/containers/linked_list.h"
#include "game/runtime/exit_registry.h"
#include "game/string/string.h"
#include "game/anim/original_data/objects.h"

namespace nfs::memory {
void* OpenNamedPool_4662e0(unsigned, unsigned, const char*, unsigned);
int bCountFreeSlots(const void*);
}
namespace nfs::anim {
namespace {
void* volatile& Pool() { return *reinterpret_cast<void* volatile*>(NFS_AT(data_0090DA80)); }
volatile unsigned char& PoolReady() { return *reinterpret_cast<volatile unsigned char*>(NFS_AT(data_0090DA84)); }
CAnimSkeleton* Ring() { return reinterpret_cast<CAnimSkeleton*>(NFS_AT(data_0090DB00)); }
__attribute__((force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
CAnimSkeleton* NFS_THISCALL DrainAnimationSkeletonRegistry(CAnimSkeleton* ring) {
    SkeletonRegistry::Clear(ring);
    return ring;
}

void ReleaseAnimationSkeletonRegistry() { DrainAnimationSkeletonRegistry(Ring()); }

int InitializeAnimationSkeletonRegistry() {
    containers::RingLinks::InitializeSentinel(
        reinterpret_cast<containers::RingLinks*>(Ring()));
    return runtime::ExitRegistry::RegisterAtExit(&ReleaseAnimationSkeletonRegistry);
}

struct __attribute__((may_alias)) ChunkHeader { volatile unsigned kind, size; };
}
CAnimSkeleton* SkeletonRegistry::Allocate() {
    if (PoolReady() == 0) {
        Pool() = memory::OpenNamedPool_4662e0(0x28u, 8u,
            reinterpret_cast<const char*>(NFS_AT(rdata_008935F4)), 0u);
        PoolReady() = 1;
    }
    return static_cast<CAnimSkeleton*>(reinterpret_cast<::nfs::memory::SlotPool*>(Pool())->Allocate());
}
void SkeletonRegistry::Release(CAnimSkeleton* skeleton) {
    CodeAt<void(void*, void*)>(0x00463ca0u)(Pool(), skeleton);
    const int total = CodeAt<int(void*)>(0x0045f160u)(Pool());
    const int free = memory::bCountFreeSlots(Pool());
    if (free == total) {
        ::nfs::memory::SlotPoolManager::DestroyCurrent(Pool());
        Pool() = nullptr;
        PoolReady() = 0;
    }
}
CAnimSkeleton* SkeletonRegistry::Find(unsigned nameHash) {
    volatile unsigned word = nameHash;
    return FindArgument(word);
}
CAnimSkeleton* SkeletonRegistry::FindArgument(const volatile unsigned& word) {
    CAnimSkeleton* current = Ring()->next;
    if (current == Ring()) return nullptr;
    const unsigned key = word;
    do {
        const char* const name = current->name;
        if (name != nullptr && str::Hash(name) == key) return current;
        current = current->next;
    } while (current != Ring());
    return nullptr;
}
int SkeletonRegistry::Load(void* chunk) {
    auto* const header = static_cast<ChunkHeader*>(chunk);
    if (header->kind != 0x00e34009u) return 0;
    CAnimSkeleton* const allocation = Allocate();
    CAnimSkeleton* const skeleton = allocation != nullptr ? allocation->Initialize() : nullptr;
    const unsigned size = header->size;
    const unsigned base = reinterpret_cast<unsigned>(chunk);
    const unsigned start = (base + 0x17u) & 0xfffffff0u;
    skeleton->LoadPayload(reinterpret_cast<void*>(start), size - start + base + 8u);
    skeleton->chunk = chunk;
    CAnimSkeleton* const previous = Ring()->previous;
    previous->next = skeleton;
    Ring()->previous = skeleton;
    skeleton->previous = previous;
    skeleton->next = Ring();
    return 1;
}
int SkeletonRegistry::Unload(void* chunk) {
    volatile unsigned word = reinterpret_cast<unsigned>(chunk);
    return UnloadArgument(word);
}
int SkeletonRegistry::UnloadArgument(const volatile unsigned& word) {
    auto* const header = reinterpret_cast<ChunkHeader*>(word);
    if (header->kind != 0x00e34009u) return 0;
    CAnimSkeleton* current = Ring()->next;
    while (current != Ring()) {
        // The retail loop captures the argument, then next, before cleanup.
        void* const chunk = reinterpret_cast<void*>(word);
        void* const owner = current->chunk;
        CAnimSkeleton* const next = current->next;
        if (owner == chunk) {
            CAnimSkeleton* const previous = current->previous;
            previous->next = next;
            next->previous = previous;
            current->Cleanup();
            Release(current);
        }
        current = next;
    }
    return 1;
}
void SkeletonRegistry::Clear(CAnimSkeleton* ring) {
    for (CAnimSkeleton* current = ring->next; current != ring; current = ring->next) {
        CAnimSkeleton* const next = current->next;
        CAnimSkeleton* const previous = current->previous;
        previous->next = next;
        next->previous = previous;
        Release(current);
    }
}
}  // namespace nfs::anim

namespace nfs::anim {
namespace {

unsigned InitializeRootSkeletonHash() {
    const unsigned key = str::Hash(
        reinterpret_cast<const char*>(NFS_AT(rdata_00893B48)));
    *reinterpret_cast<volatile unsigned*>(NFS_AT(data_0090DCA0)) = key;
    return key;
}

}  // namespace
}  // namespace nfs::anim

// ROOT
NFS_BIND_CODE(0x00884ab0, nfs::anim::InitializeRootSkeletonHash);
NFS_DIAGNOSTIC_CODE(0x00884ab0, nfs::anim::InitializeRootSkeletonHash);
NFS_BIND_CODE(0x0044c290, nfs::anim::DrainAnimationSkeletonRegistry);
NFS_DIAGNOSTIC_CODE(0x0044c290, nfs::anim::DrainAnimationSkeletonRegistry);
NFS_BIND_CODE(0x00884b20, nfs::anim::InitializeAnimationSkeletonRegistry);
NFS_DIAGNOSTIC_CODE(0x00884b20, nfs::anim::InitializeAnimationSkeletonRegistry);
