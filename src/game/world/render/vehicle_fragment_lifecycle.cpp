#include "game/world/original_data/world_object_slots.h"
#include "game/world/render/vehicle_fragment_connection.h"
#include "game/containers/linked_list.h"
#include "game/runtime/exit_registry.h"
#include "core/hook.h"
#include "game/world/render/world_model.h"
#include "game/memory/pools/objpool.h"
#include "game/memory/runtime_memory.h"
#include "core/field.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

namespace nfs::car {
int IdForKey_73a040(unsigned key);
}

namespace nfs::world {
namespace {
using Word = unsigned __attribute__((may_alias));
struct __attribute__((may_alias)) FragmentSource {
    unsigned unknown00;
    void* volatile owner;
    unsigned volatile id;
    unsigned volatile part;
    void* volatile key;
};
struct __attribute__((may_alias)) FragmentSeed {
    unsigned unknown00;
    FragmentSource* volatile source;
};
static_assert(offsetof(FragmentSeed, source) == 4);
static_assert(offsetof(FragmentSource, owner) == 4);
static_assert(offsetof(FragmentSource, id) == 8);
static_assert(offsetof(FragmentSource, part) == 0xc);
static_assert(offsetof(FragmentSource, key) == 0x10);

template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
using Link = VehicleFragmentConnection::Link;
Link& FragmentHead() {
    return *reinterpret_cast<Link*>(NFS_AT(bss_009B27E4));
}
containers::RingLinks* VehicleFragmentConnectionsRing() {
    return reinterpret_cast<containers::RingLinks*>(&FragmentHead());
}
void ReleaseVehicleFragmentConnections() { VehicleFragmentConnectionsRing()->ClearDeleting(0x10u); }
int InitializeVehicleFragmentConnections() {
    containers::RingLinks::InitializeSentinel(VehicleFragmentConnectionsRing());
    return runtime::ExitRegistry::RegisterAtExit(&ReleaseVehicleFragmentConnections);
}

void InitializeLocalTransform(VehicleFragmentConnection* owner) {
    auto* const words = reinterpret_cast<volatile Word*>(owner->localTransform);
    // Native clears all twelve off-diagonal words before the four ones.
    const unsigned cleared[] = {1u, 2u, 3u, 4u, 6u, 7u, 8u, 9u, 11u, 12u, 13u, 14u};
    for (unsigned i : cleared)
        words[i] = 0u;
    words[0] = 0x3f800000u;
    words[5] = 0x3f800000u;
    words[10] = 0x3f800000u;
    words[15] = 0x3f800000u;
}
}

struct VehicleFragmentConnection::Lifetime {
    VehicleFragmentConnection* owner;
    const void* seed;
    volatile int stage = -1;
};

void VehicleFragmentConnection::ReleaseCredit(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    const int stage = lifetime.stage;
    lifetime.stage = stage - 1;
    if (stage == 1) lifetime.owner->reference.Destroy();
    else if (stage == 0) lifetime.owner->connection.Destroy();
}
void VehicleFragmentConnection::ReleaseRemaining(void* payload) {
    if (static_cast<Lifetime*>(payload)->stage >= 0)
        platform::RunWithRuntimeCleanup(ReleaseCredit, ReleaseRemaining, payload);
}
VehicleFragmentConnection* VehicleFragmentConnection::Initialize(
        void* storage, const void* seed) {
    Lifetime lifetime{static_cast<VehicleFragmentConnection*>(storage), seed};
    platform::RunWithRuntimeCleanup(ConstructStorage, ReleaseRemaining, &lifetime);
    return lifetime.owner;
}
void VehicleFragmentConnection::ConstructStorage(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    VehicleFragmentConnection* const owner = lifetime.owner;
    const auto* const seed = static_cast<const FragmentSeed*>(lifetime.seed);
    sim::SimConnection::Initialize(owner, seed);
    lifetime.stage = 0;
    owner->connection.vtable = NFS_AT(rdata_008B4BDC, 4u);
    owner->reference.InitializeDirect(0u);
    owner->partKey = nullptr;
    owner->resolvedPart = 0u;
    owner->model = nullptr;
    owner->replacementTable = nullptr;
    owner->extraData = nullptr;
    void* const tail = FragmentHead().previous;
    Link* const node = &owner->link;
    static_cast<Link*>(tail)->next = node;
    FragmentHead().previous = node;
    node->previous = tail;
    node->next = &FragmentHead();
    FragmentSource* const source = seed->source;
    const unsigned id = source->id;
    lifetime.stage = 1;
    owner->reference.Rebind(id);
    owner->ownerSource = source->owner;
    const unsigned part = source->part;
    static_cast<volatile int&>(owner->partColumn) =
        car::IdForKey_73a040(part);
    owner->partKey = source->key;
    InitializeLocalTransform(owner);
    lifetime.stage = -1;
}

void VehicleFragmentConnection::Destroy() {
    Lifetime lifetime{this, nullptr};
    platform::RunWithRuntimeCleanup(DestroyStorage, ReleaseRemaining, &lifetime);
}
void VehicleFragmentConnection::DestroyStorage(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    VehicleFragmentConnection* const owner = lifetime.owner;
    owner->connection.vtable = NFS_AT(rdata_008B4BDC, 4u);
    void* const next = owner->link.next;
    void* const previous = owner->link.previous;
    static_cast<Link*>(previous)->next = next;
    static_cast<Link*>(next)->previous = previous;
    const int column = static_cast<const volatile int&>(owner->partColumn);
    lifetime.stage = 1;
    if (column != -1) static_cast<volatile int&>(owner->partColumn) = -1;
    void* const replacement = owner->replacementTable;
    if (replacement != nullptr)
        memory::runtime::Release(replacement);
    WorldModel* const model = owner->model;
    if (model != nullptr) {
        model->Destroy();
        memory::ObjPool::ReleaseObjectTo(reinterpret_cast<memory::ObjPool*>(WorldModelPool()), model);
        owner->model = nullptr;
    }
    lifetime.stage = 0;
    owner->reference.Destroy();
    lifetime.stage = -1;
    owner->connection.Destroy();
}
}  // namespace nfs::world

NFS_BIND_CODE(0x0088b8e0, nfs::world::InitializeVehicleFragmentConnections);
NFS_DIAGNOSTIC_CODE(0x0088b8e0, nfs::world::InitializeVehicleFragmentConnections);
