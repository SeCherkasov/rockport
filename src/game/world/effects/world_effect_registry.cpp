#include "game/world/effects/world_effect_connection.h"
#include "game/containers/linked_list.h"
#include "game/runtime/exit_registry.h"
#include "core/hook.h"

namespace nfs::world {

namespace {
constexpr auto connectionHookOffset = offsetof(WorldEffectConnection, next);
constinit containers::RingLinks worldEffectConnections{};

containers::RingLinks& WorldEffectConnectionsRing() {
    return worldEffectConnections;
}

void ReleaseWorldEffectConnections() {
    WorldEffectConnectionsRing().ClearDeleting(connectionHookOffset);
}

int InitializeWorldEffectConnections() {
    containers::RingLinks::InitializeSentinel(&WorldEffectConnectionsRing());
    return runtime::ExitRegistry::RegisterAtExit(&ReleaseWorldEffectConnections);
}
}  // namespace

void WorldEffectConnection::LinkAtTail() {
    WorldEffectConnectionsRing().LinkAtTail(reinterpret_cast<unsigned char*>(this) + connectionHookOffset);
}

void WorldEffectConnection::FetchData(unsigned stepBits) { FetchArgument(stepBits); }

void WorldEffectConnection::FetchArgument(const volatile unsigned& stepBits) {
    auto& ring = WorldEffectConnectionsRing();
    void* link = static_cast<volatile containers::RingLinks&>(ring).next;
    const unsigned capturedStep = stepBits;
    while (link != &ring) {
        auto* const connection = link != nullptr
            ? reinterpret_cast<WorldEffectConnection*>(static_cast<unsigned char*>(link) -
                                                       connectionHookOffset)
            : nullptr;
        connection->Update(capturedStep);
        link = connection->next;
    }
}

struct WorldEffectRegistryEntries {
    static void Fetch(const volatile unsigned& step) {
        WorldEffectConnection::FetchArgument(step);
    }
};
__attribute__((naked)) void FetchData_7799f0(unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tcall %P0\n\t"
                 "lea 4(%%esp),%%esp\n\tret"
                 :: "i"(&WorldEffectRegistryEntries::Fetch));
}

}  // namespace nfs::world

NFS_BIND_CODE(0x007799f0, nfs::world::FetchData_7799f0);
NFS_DIAGNOSTIC_CODE(0x007799f0, nfs::world::FetchData_7799f0);

NFS_BIND_CODE(0x0088d6d0, nfs::world::InitializeWorldEffectConnections);
NFS_DIAGNOSTIC_CODE(0x0088d6d0, nfs::world::InitializeWorldEffectConnections);
