#include "core/original_data/shared/simulation_dispatch_tables.h"
#include "game/world/vehicles/world_body_connection.h"
#include "game/containers/linked_list.h"
#include "game/runtime/exit_registry.h"
#include "core/hook.h"
#include "game/world/collision/world_connection_server.h"
#include "game/world/collision/world_connection_record.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

namespace nfs::math {
void PermuteMatrixAxes(float* destination, const float* source);
}  // namespace nfs::math

namespace nfs::world {
namespace {
struct __attribute__((may_alias)) BodySource {
    unsigned unknown00;
    unsigned matrixBits[16];
    unsigned volatile id;
};
struct __attribute__((may_alias)) BodySeed {
    void* unknown00;
    BodySource* volatile source;
};
static_assert(offsetof(BodySource, id) == 0x44);
static_assert(offsetof(BodySeed, source) == 4);
unsigned BodyTable() { return NFS_AT(worldBodyConnectionDispatch); }
WorldBodyLink& BodyHead() {
    return *reinterpret_cast<WorldBodyLink*>(NFS_AT(bss_009B3A6C));
}
containers::RingLinks* WorldBodyConnectionsRing() {
    return reinterpret_cast<containers::RingLinks*>(&BodyHead());
}
void ReleaseWorldBodyConnections() { WorldBodyConnectionsRing()->ClearDeleting(0x10u); }
int InitializeWorldBodyConnections() {
    containers::RingLinks::InitializeSentinel(WorldBodyConnectionsRing());
    return runtime::ExitRegistry::RegisterAtExit(&ReleaseWorldBodyConnections);
}

}  // namespace

struct WorldBodyConnection::Lifetime {
    WorldBodyConnection* body;
    const void* seed;
    volatile int stage = -1;
};

void WorldBodyConnection::ReleaseBase(void* payload) {
    auto& operation = *static_cast<Lifetime*>(payload);
    const int stage = operation.stage;
    operation.stage = -1;
    if (stage == 0) operation.body->connection.Destroy();
}

WorldBodyConnection* WorldBodyConnection::Initialize(void* storage, const void* seed) {
    // Native captures the seed pointer before entering the base constructor.
    Lifetime operation{static_cast<WorldBodyConnection*>(storage), seed};
    platform::RunWithRuntimeCleanup(ConstructStorage, ReleaseBase, &operation);
    return operation.body;
}

void WorldBodyConnection::ConstructStorage(void* payload) {
    auto& operation = *static_cast<Lifetime*>(payload);
    WorldBodyConnection* const body = operation.body;
    const auto* const seed = static_cast<const BodySeed*>(operation.seed);
    sim::SimConnection::Initialize(body, seed);
    body->connection.vtable = BodyTable();
    body->id = 0;
    WorldBodyLink* const tail = BodyHead().previous;
    operation.stage = 0;
    WorldBodyLink* const node = &body->link;
    tail->next = node;
    BodyHead().previous = node;
    node->previous = tail;
    WorldConnectionServer* const server = WorldConnectionServer::Current();
    node->next = &BodyHead();
    BodySource* const source = seed->source;
    const unsigned id = source->id;
    body->id = id;
    auto* const record = static_cast<WorldConnectionRecord*>(server->Acquire(id));
    body->record = record;
    math::PermuteMatrixAxes(reinterpret_cast<float*>(record),
                           reinterpret_cast<const float*>(source->matrixBits));
    operation.stage = -1;
}

void WorldBodyConnection::Destroy() {
    Lifetime operation{this, nullptr};
    platform::RunWithRuntimeCleanup(DestroyStorage, ReleaseBase, &operation);
}

void WorldBodyConnection::DestroyStorage(void* payload) {
    auto& operation = *static_cast<Lifetime*>(payload);
    WorldBodyConnection* const body = operation.body;
    body->connection.vtable = BodyTable();
    const unsigned id = body->id;
    WorldConnectionServer* const server = WorldConnectionServer::Current();
    operation.stage = 0;
    server->Release(id);
    WorldBodyLink* const previous = body->link.previous;
    WorldBodyLink* const next = body->link.next;
    previous->next = next;
    next->previous = previous;
    operation.stage = -1;
    body->connection.Destroy();
}
}  // namespace nfs::world

NFS_BIND_CODE(0x0088d670, nfs::world::InitializeWorldBodyConnections);
NFS_DIAGNOSTIC_CODE(0x0088d670, nfs::world::InitializeWorldBodyConnections);
