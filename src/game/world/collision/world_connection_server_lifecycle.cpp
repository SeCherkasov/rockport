#include "core/original_data/shared/simulation_dispatch_tables.h"
#include "game/containers/ordered_tree_sentinels.h"
#include "game/memory/pools/fast_mem_object_lifetime.h"
#include "game/world/collision/world_connection_server.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/containers/ordered_tree.h"
#include "game/memory/pools/fast_memory.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

namespace nfs::world {
namespace {
struct __attribute__((may_alias)) ServerMapHead {
    containers::OrderedTreeLinks links;
    unsigned char unknown0c[8];
    unsigned char color;
    unsigned char volatile isNil;
};
static_assert(offsetof(ServerMapHead, isNil) == 0x15);
static_assert(sizeof(ServerMapHead) == 0x18);

unsigned ServerTable() { return NFS_AT(worldConnectionAndNetTreeDispatch); }
void* IdMap(WorldConnectionServer* server) {
    return reinterpret_cast<void*>(reinterpret_cast<unsigned>(server) + 4u);
}
}  // namespace

constinit WorldConnectionServer* WorldConnectionServer::publishedServer_ = nullptr;

struct WorldConnectionServer::Initialization {
    WorldConnectionServer* volatile storage = nullptr;
    volatile int stage = -1;
};

void WorldConnectionServer::ConstructServices(void* payload) {
    auto& operation = *static_cast<Initialization*>(payload);
    auto* const server = static_cast<WorldConnectionServer*>(
        memory::FastMem::Global().Allocate(0x10u, nullptr));
    operation.storage = server;
    operation.stage = 0;
    if (server != nullptr) {
        server->table = ServerTable();
        // This accepted sentinel provider initializes only the observed links
        // and marker bytes, preserving its partial null-address guards.
        auto* const created = static_cast<ServerMapHead*>(::nfs::containers::AllocateSentinel_772030());
        server->end = created;
        created->isNil = 1;
        auto* const rootHead = static_cast<ServerMapHead*>(server->end);
        rootHead->links.parent = &rootHead->links;
        auto* const firstHead = static_cast<ServerMapHead*>(server->end);
        firstHead->links.left = &firstHead->links;
        auto* const lastHead = static_cast<ServerMapHead*>(server->end);
        lastHead->links.right = &lastHead->links;
        server->count = 0;
    }
    static_cast<WorldConnectionServer* volatile&>(SharedServer()) = server;
    // The native allocation credit lasts through the global publication.
    operation.stage = -1;
}

void WorldConnectionServer::ReleaseUnpublished(void* payload) {
    auto& operation = *static_cast<Initialization*>(payload);
    const int stage = operation.stage;
    operation.stage = -1;
    if (stage == 0) {
        WorldConnectionServer* const storage = operation.storage;
        if (storage != nullptr)
            memory::FastMem::Global().Free(storage, 0x10u, nullptr);
    }
}

void WorldConnectionServer::InitializeServices() {
    Initialization operation;
    platform::RunWithRuntimeCleanup(ConstructServices, ReleaseUnpublished, &operation);
}

void WorldConnectionServer::ShutdownServices() {
    WorldConnectionServer* const held = SharedServer();
    if (held != nullptr) {
        using Delete = void NFS_THISCALL(WorldConnectionServer*, unsigned);
        auto* const table = *reinterpret_cast<Delete***>(held);
        table[0](held, 1u);
    }
    SharedServer() = nullptr;
}

void WorldConnectionServer::Destroy() {
    table = ServerTable();
    auto* const initialHead = static_cast<ServerMapHead*>(end);
    containers::OrderedTreeLinks* const first = initialHead->links.left;
    void* answer;
    using EraseRange = void* NFS_THISCALL(void*, void**, void*, void*);
    CodeAt<EraseRange>(0x007814b0u)(IdMap(this), &answer, first, initialHead);
    void* const head = end;
    if (head != nullptr) memory::FastMem::Global().Free(head, 0x18u, nullptr);
    end = nullptr;
    count = 0;
}

void WorldConn_InitServices() { WorldConnectionServer::InitializeServices(); }
void NFS_THISCALL Destroy_7868f0(void* self) {
    static_cast<WorldConnectionServer*>(self)->Destroy();
}
}  // namespace nfs::world

NFS_BIND_CODE(0x00768b90, nfs::world::WorldConnectionServer::ShutdownServices);
NFS_DIAGNOSTIC_CODE(0x00768b90, nfs::world::WorldConnectionServer::ShutdownServices);

NFS_BIND_CODE(0x00789290, nfs::world::WorldConn_InitServices);
NFS_DIAGNOSTIC_CODE(0x00789290, nfs::world::WorldConn_InitServices);
NFS_BIND_CODE(0x007868f0, nfs::world::Destroy_7868f0);
NFS_DIAGNOSTIC_CODE(0x007868f0, nfs::world::Destroy_7868f0);
NFS_BIND_CODE(0x007891f0, nfs::memory::FastMemObjectLifetime<nfs::world::WorldConnectionServer>::DeleteEntry);
NFS_DIAGNOSTIC_CODE(0x007891f0, nfs::memory::FastMemObjectLifetime<nfs::world::WorldConnectionServer>::DeleteEntry);
