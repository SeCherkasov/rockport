#include "game/frontend/map/chopped_minimap_cache.h"
#include "game/memory/scalar_deleting_storage.h"
#include "game/frontend/legacy/minimap.h"
#include "game/memory/pools/pooled_list_nodes.h"
#include "core/hook.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void NFS_THISCALL DrainNodes_594310(void*);
void NFS_THISCALL DrainPooledList_59c930(void*);

namespace {
typedef unsigned Word __attribute__((may_alias));
typedef void* Pointer __attribute__((may_alias));
template<class T> volatile T& At(const volatile void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(const_cast<unsigned char*>(
        static_cast<const volatile unsigned char*>(base)) + offset);
}
void* Offset(void* self, unsigned offset) { return static_cast<unsigned char*>(self) + offset; }
}

struct Minimap::Destruction {
    Minimap* self;
    volatile int stage;
};

void Minimap::ReleaseDestructionStage(void* payload) {
    auto& work = *static_cast<Destruction*>(payload);
    const int stage = work.stage;
    work.stage = stage - 1;
    if (stage == 1) DrainNodes_594310(Offset(work.self, 0x30));
    else DrainPooledList_59c930(work.self);
}

void Minimap::UnwindDestruction(void* payload) {
    auto& work = *static_cast<Destruction*>(payload);
    while (work.stage >= 0) {
        platform::RunWithRuntimeCleanup(ReleaseDestructionStage, UnwindDestruction, payload);
    }
}

void Minimap::DestroyArtBody(void* payload) {
    auto& work = *static_cast<Destruction*>(payload);
    Minimap* const self = work.self;
    At<Word>(self, 0) = NFS_AT(rdata_008A2034, 0xc);
    ChoppedMinimapCache* const manager = ChoppedMinimapCache::Shared();
    work.stage = 1;
    manager->Reconcile(nullptr, 0);
    work.stage = 0;
    DrainNodes_594310(Offset(self, 0x30));
    At<Word>(self, 0) = NFS_AT(rdata_008A1E80);
    void* node = At<Pointer>(self, 8);
    void* const head = Offset(self, 8);
    work.stage = -1;
    while (node != head) {
        void* const next = At<Pointer>(node, 0);
        void* const previous = At<Pointer>(node, 4);
        At<Pointer>(previous, 0) = next;
        At<Pointer>(next, 4) = previous;
        memory::PooledListNodes::Release(node);
        node = At<Pointer>(head, 0);
    }
}
void Minimap::Destroy() {
    Destruction work{this, -1};
    platform::RunWithRuntimeCleanup(DestroyArtBody, UnwindDestruction, &work);
}

void __attribute__((thiscall, noipa, force_align_arg_pointer))
Minimap::DestroyStorage(void* storage) {
    static_cast<Minimap*>(storage)->Destroy();
}
}  // namespace nfs::frontend
NFS_BIND_CODE(0x0059DAC0, nfs::frontend::Minimap::DestroyStorage);
NFS_DIAGNOSTIC_CODE(0x0059DAC0, nfs::frontend::Minimap::DestroyStorage);

NFS_BIND_CODE(0x005a6520,
    nfs::memory::DeleteOwnedStorage<0x005a6520, &nfs::frontend::Minimap::DestroyStorage>);
NFS_DIAGNOSTIC_CODE(0x005a6520,
    nfs::memory::DeleteOwnedStorage<0x005a6520, &nfs::frontend::Minimap::DestroyStorage>);
