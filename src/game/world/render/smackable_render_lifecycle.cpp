#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/world/original_data/world_object_slots.h"
#include "game/world/render/smackable_render_connection.h"
#include "game/containers/linked_list.h"
#include "game/runtime/exit_registry.h"
#include "core/hook.h"
#include "game/world/render/world_model.h"
#include "game/memory/pools/objpool.h"
#include "core/field.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

namespace nfs::world {
namespace {
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
struct __attribute__((may_alias)) Source {
    unsigned unknown00;
    unsigned volatile primary;
    unsigned volatile id;
    void* volatile extentModel;
    void* volatile alternate;
    unsigned volatile details;
};
struct __attribute__((may_alias)) Seed {
    unsigned unknown00;
    Source* volatile source;
};
static_assert(offsetof(Source, id) == 8);
static_assert(offsetof(Source, extentModel) == 0xc);
static_assert(offsetof(Source, alternate) == 0x10);
static_assert(offsetof(Source, details) == 0x14);
static_assert(offsetof(Seed, source) == 4);
SmackableRenderLink& Head() {
    return *reinterpret_cast<SmackableRenderLink*>(NFS_AT(bss_009B2A10));
}
containers::RingLinks* SmackableRenderConnectionsRing() {
    return reinterpret_cast<containers::RingLinks*>(&Head());
}
void ReleaseSmackableRenderConnections() { SmackableRenderConnectionsRing()->ClearDeleting(0x10u); }
int InitializeSmackableRenderConnections() {
    containers::RingLinks::InitializeSentinel(SmackableRenderConnectionsRing());
    return runtime::ExitRegistry::RegisterAtExit(&ReleaseSmackableRenderConnections);
}

short Dimension(void* model, unsigned offset) {
    return *reinterpret_cast<short*>(static_cast<unsigned char*>(model) + offset);
}
}

struct SmackableRenderConnection::Lifetime {
    SmackableRenderConnection* owner;
    const void* seed;
    volatile int stage = -1;
};
void SmackableRenderConnection::ReleaseCredit(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    const int stage = lifetime.stage;
    lifetime.stage = stage - 1;
    if (stage == 1) lifetime.owner->reference.Destroy();
    else if (stage == 0) lifetime.owner->connection.Destroy();
}
void SmackableRenderConnection::ReleaseRemaining(void* payload) {
    if (static_cast<Lifetime*>(payload)->stage >= 0)
        platform::RunWithRuntimeCleanup(ReleaseCredit, ReleaseRemaining, payload);
}
SmackableRenderConnection* SmackableRenderConnection::Initialize(void* storage,
                                                               const void* seed) {
    Lifetime lifetime{static_cast<SmackableRenderConnection*>(storage), seed};
    platform::RunWithRuntimeCleanup(ConstructStorage, ReleaseRemaining, &lifetime);
    return lifetime.owner;
}
void SmackableRenderConnection::ConstructStorage(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    SmackableRenderConnection* const owner = lifetime.owner;
    const auto* const seed = static_cast<const Seed*>(lifetime.seed);
    sim::SimConnection::Initialize(owner, seed);
    owner->connection.vtable = NFS_AT(rdata_008B4B64, 0x18u);
    lifetime.stage = 0;
    owner->modelName = 0;
    owner->reference.InitializeDirect(0u);
    owner->model = nullptr;
    for (unsigned i = 0; i != 4; ++i) StoreWord(owner->extent, 4u * i, 0u);
    owner->unknown90 = 0;
    SmackableRenderLink* const tail = Head().previous;
    SmackableRenderLink* const node = &owner->link;
    tail->next = node;
    Head().previous = node;
    node->previous = tail;
    node->next = &Head();
    Source* const source = seed->source;
    const unsigned id = source->id;
    lifetime.stage = 1;
    owner->reference.Rebind(id);
    owner->modelTree = source->alternate;
    owner->modelName = source->primary;
    void* const extentModel = source->extentModel;
    owner->modelTreeIndex = source->details;
    const float scale = NFS_OBJ(earlySharedFloat0p001);
    const long double x = static_cast<long double>(Dimension(extentModel, 0x18u)) * scale;
    const long double y = static_cast<long double>(Dimension(extentModel, 0x1au)) * scale;
    const long double z = static_cast<long double>(Dimension(extentModel, 0x1cu)) * scale;
    StoreWord(owner, 0x40u, static_cast<float>(-z));
    StoreWord(owner, 0x44u, static_cast<float>(x));
    StoreWord(owner, 0x48u, static_cast<float>(-y));
    lifetime.stage = -1;
}
void SmackableRenderConnection::Destroy() {
    Lifetime lifetime{this, nullptr};
    platform::RunWithRuntimeCleanup(DestroyStorage, ReleaseRemaining, &lifetime);
}
void SmackableRenderConnection::DestroyStorage(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    SmackableRenderConnection* const owner = lifetime.owner;
    owner->connection.vtable = NFS_AT(rdata_008B4B64, 0x18u);
    SmackableRenderLink* const next = owner->link.next;
    SmackableRenderLink* const previous = owner->link.previous;
    previous->next = next;
    next->previous = previous;
    WorldModel* const model = owner->model;
    lifetime.stage = 1;
    if (model != nullptr) {
        model->Destroy();
        memory::ObjPool::ReleaseObjectTo(reinterpret_cast<memory::ObjPool*>(WorldModelPool()), model);
        owner->model = nullptr;
    }
    owner->reference.Rebind(0u);
    lifetime.stage = 0;
    owner->reference.Destroy();
    lifetime.stage = -1;
    owner->connection.Destroy();
}
}  // namespace nfs::world

NFS_BIND_CODE(0x0088b490, nfs::world::InitializeSmackableRenderConnections);
NFS_DIAGNOSTIC_CODE(0x0088b490, nfs::world::InitializeSmackableRenderConnections);
