#include "game/world/triggers/world_publication.h"
#include "game/memory/runtime_memory.h"
#include "game/world/spatial/managed_grid_updates.h"
#include "game/containers/ordered_tree_construction.h"
#include "game/containers/ordered_tree_sentinels.h"
#include "game/stl/legacy/nodetraits.h"
#include "game/runtime/exit_registry.h"
#include "game/world/collision/wcollider.h"
#include "game/world/collision/wcollisionassets.h"
#include "game/world/triggers/wtriggermanager.h"

#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/memory/pools/fast_memory.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

namespace nfs::world {

namespace {
// Only the prefix read by the removal operation at 785430 is described here.
struct __attribute__((may_alias)) TriggerStorage {
    unsigned char unknown00[0x10];
    unsigned volatile flags;
    unsigned unknown14;
    void* volatile extra;
    unsigned char unknown1c[0x14];
    unsigned volatile bounds[4];
};
static_assert(offsetof(TriggerStorage, flags) == 0x10);
static_assert(offsetof(TriggerStorage, extra) == 0x18);
static_assert(offsetof(TriggerStorage, bounds) == 0x30);

containers::OrderedTreeStorage* ColliderRegistry() {
    return reinterpret_cast<containers::OrderedTreeStorage*>(NFS_AT(bss_009B3A08));
}
__attribute__((force_align_arg_pointer, no_icf, optimize("no-optimize-sibling-calls")))
void ReleaseColliderRegistry() {
    stl::Tidy<stl::Node18>(reinterpret_cast<stl::TreeOf<stl::Node18>*>(ColliderRegistry()));
}
int InitializeColliderRegistry() {
    ColliderRegistry()->ConstructEmpty({&containers::AllocateSentinel_771d20, 0x15});
    return runtime::ExitRegistry::RegisterAtExit(&ReleaseColliderRegistry);
}

void UnregisterCollider(WCollider* collider, void*& iterator) {
    // Both operations publish their iterator into the same caller-owned cell.
    using MapOperation = void* NFS_THISCALL(void*, void**, void*);
    void* const registry = ColliderRegistry();
    CodeAt<MapOperation>(0x0077c500u)(registry, &iterator, &collider->field_90);
    void* const found = static_cast<void* volatile&>(iterator);
    void* const end = *reinterpret_cast<void* const volatile*>(
        NFS_AT(bss_009B3A08, 4u));
    if (found != end)
        CodeAt<MapOperation>(0x0077fef0u)(registry, &iterator, found);
}
}  // namespace

void WCollider::Release() {
    void* iterator = this;
    ReleaseWithIterator(iterator);
}

void WCollider::ReleaseWithIterator(void*& iterator) {
    auto* const observed = static_cast<volatile WCollider*>(Opaque(this));
    // Unsigned subtraction preserves DEC's wraparound and zero test.
    const unsigned remaining = observed->references - 1u;
    observed->references = remaining;
    if (remaining != 0u) return;
    UnregisterCollider(this, iterator);
    WCollider::Destroy(this);
    memory::FastMem::Global().Free(this, 0x98u, nullptr);
}

void WCollisionAssets::RemoveTrigger(WTrigger* trigger) {
    auto* const storage = reinterpret_cast<TriggerStorage*>(trigger);
    unsigned bounds[4];
    bounds[0] = storage->bounds[0];
    bounds[1] = storage->bounds[1];
    bounds[2] = storage->bounds[2];
    bounds[3] = storage->bounds[3];
    ManagedGridUpdates::RelocateElement(bounds, nullptr, 1, trigger);
    if ((storage->flags & 0x10000u) != 0u) return;
    void* const extra = storage->extra;
    if (extra != nullptr) ::nfs::memory::runtime::Release(extra);
    auto* const manager = *reinterpret_cast<WTriggerManager* const volatile*>(
        NFS_AT(publishedWorldTriggerManager));
    if (manager != nullptr) manager->RemoveReferences(trigger);
    memory::FastMem::Global().Free(trigger, 0x40u, nullptr);
}

struct ColliderLifetimeEntries {
    static void Release(void*& iterator) {
        auto* const collider = static_cast<WCollider*>(
            static_cast<void* volatile&>(iterator));
        collider->ReleaseWithIterator(iterator);
    }
};

// CDECL1: the two map calls write into the original E+4 argument cell.
__attribute__((naked)) void WCollider_Destroy(void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tcall %P0\n\t"
                 "lea 4(%%esp),%%esp\n\tret"
                 :: "i"(&ColliderLifetimeEntries::Release));
}

// The native entry ignores ECX and cleans the single trigger argument.
void NFS_THISCALL WCollisionAssets_RemoveTrigger(void*, void* trigger) {
    WCollisionAssets::RemoveTrigger(static_cast<WTrigger*>(trigger));
}
}  // namespace nfs::world

NFS_BIND_CODE(0x00785270, nfs::world::WCollider_Destroy);
NFS_DIAGNOSTIC_CODE(0x00785270, nfs::world::WCollider_Destroy);
NFS_BIND_CODE(0x00785430, nfs::world::WCollisionAssets_RemoveTrigger);
NFS_DIAGNOSTIC_CODE(0x00785430, nfs::world::WCollisionAssets_RemoveTrigger);

NFS_BIND_CODE(0x0088ef40, nfs::world::ReleaseColliderRegistry);
NFS_DIAGNOSTIC_CODE(0x0088ef40, nfs::world::ReleaseColliderRegistry);
NFS_BIND_CODE(0x0088d480, nfs::world::InitializeColliderRegistry);
NFS_DIAGNOSTIC_CODE(0x0088d480, nfs::world::InitializeColliderRegistry);
