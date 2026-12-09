#include "game/world/original_data/scenery_effect_slots.h"
#include "game/world/effects/skid_set.h"
#include "game/containers/linked_list.h"
#include "game/memory/pools/objpool.h"
#include "game/runtime/exit_registry.h"
#include "game/memory/pools/pooled_list_nodes.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

namespace nfs::world {
int bIsSlotPoolFull(const void* self);
using bIsSlotPoolFullFn = int(const void* self);

namespace {
template<class T> T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

memory::ObjPool* SkidSetPool() {
    return reinterpret_cast<memory::ObjPool*>(NFS_OBJ(skidSetPool));
}

containers::RingLinks* LoadedSkidSets() {
    return OpaqueAt<containers::RingLinks>(NFS_AT(bss_009AA4D0));
}

void NFS_THISCALL DrainSkidSetRing(void* storage) {
    static_cast<containers::RingLinks*>(storage)->DrainPooled(
        &SkidSet::DestroyMembership, OpaqueAt<memory::ObjPool*>(NFS_AT(skidSetPool)));
}

void ReleaseLoadedSkidSets() { DrainSkidSetRing(LoadedSkidSets()); }

int InitializeSkidSetRing() {
    containers::RingLinks::InitializeSentinel(LoadedSkidSets());
    return runtime::ExitRegistry::RegisterAtExit(&ReleaseLoadedSkidSets);
}
}  // namespace

// 0x0072D470, 54 bytes. Detaches a skid set's membership: when the owner chain
// [+0x2C] -> [0] -> +0x2C is complete, zeroes the word it points at and
// the link +0x2C; then unlinks the list node +0x28 from its ring (next at
// +0x0, previous at +0x4) and frees it (bPNode::Free 0x00466440, cdecl,
// one word). thiscall, bare `ret`.

void NFS_THISCALL SkidSet::DestroyMembership(void* self) {
    void** const holder = At<void**>(self, 0x2c);
    if (holder != nullptr) {
        void* const owner = *holder;
        if (owner != nullptr) {
            unsigned* const back = At<unsigned*>(owner, 0x2c);
            if (back != nullptr) {
                *back = 0;
                At<unsigned>(owner, 0x2c) = 0;
            }
        }
    }
    void* const node = At<void*>(self, 0x28);
    void* const next = At<void*>(node, 0x0);
    void* const previous = At<void*>(node, 0x4);
    At<void*>(previous, 0x0) = next;
    At<void*>(next, 0x4) = previous;
    ::nfs::memory::PooledListNodes::Release(node);
}

// The identical native inline release occurs in the factory and clan teardown.
// All null checks, held values, pointer reloads and publication order are kept.
__attribute__((force_align_arg_pointer))
void SkidSet::ReleasePooled(void* set) {
    void* const next = At<void*>(set, 0x0);
    void* const prev = At<void*>(set, 0x4);
    At<void*>(prev, 0x0) = next;
    At<void*>(next, 0x4) = prev;
    void* const maker = At<void*>(set, 0x2c);
    if (maker != nullptr) {
        void* const current = At<void*>(maker, 0x0);
        if (current != nullptr) {
            void* const back = At<void*>(current, 0x2c);
            if (back != nullptr) {
                At<void*>(back, 0x0) = nullptr;
                At<void*>(current, 0x2c) = nullptr;
            }
        }
    }
    void* const node = At<void*>(set, 0x28);
    void* const after = At<void*>(node, 0x0);
    void* const before = At<void*>(node, 0x4);
    At<void*>(before, 0x0) = after;
    At<void*>(after, 0x4) = before;
    ::nfs::memory::PooledListNodes::Release(node);
    memory::ObjPool::ReleaseObjectTo(SkidSetPool(), set);
}

// Original 0x0072F030: cdecl, five words, final binary32 intensity word,
// full constructed pointer in EAX, plain RET. Allocation failure stays unchecked.
__attribute__((force_align_arg_pointer))
void* SkidSet::Create(void* maker, const float* where, const float* other,
                       int kind, float intensity) {
    if (::nfs::Named<::nfs::world::bIsSlotPoolFullFn>(&::nfs::world::bIsSlotPoolFull)(
            SkidSetPool()) != 0) {
        ReleasePooled(LoadedSkidSets()->previous);
    }
    void* const block = memory::ObjPool::TakeFreeFrom(SkidSetPool());
    void* set = nullptr;
    if (block != nullptr) {
        set = SkidSet::Initialize(
            block, maker, where, other, kind, intensity);
    }
    auto* const head = LoadedSkidSets();
    void* const first = head->next;
    head->next = set;
    At<void*>(first, 0x4) = set;
    At<void*>(set, 0x0) = first;
    At<void*>(set, 0x4) = head;
    return set;
}

}  // namespace nfs::world

NFS_BIND_CODE(0x0072f030, nfs::world::SkidSet::Create);
NFS_DIAGNOSTIC_CODE(0x0072f030, nfs::world::SkidSet::Create);
NFS_BIND_CODE(0x0072d470, nfs::world::SkidSet::DestroyMembership);
NFS_DIAGNOSTIC_CODE(0x0072d470, nfs::world::SkidSet::DestroyMembership);
NFS_BIND_CODE(0x0072e410, nfs::world::DrainSkidSetRing);
NFS_DIAGNOSTIC_CODE(0x0072e410, nfs::world::DrainSkidSetRing);
NFS_BIND_CODE(0x00889ca0, nfs::world::InitializeSkidSetRing);
NFS_DIAGNOSTIC_CODE(0x00889ca0, nfs::world::InitializeSkidSetRing);
