#include "core/original_data/shared/simulation_dispatch_tables.h"
#include "game/sim/connection.h"
#include "game/memory/pools/fast_memory.h"
#include "core/original_data/shared/objects.h"
#include "game/sim/original_data/objects.h"

namespace nfs::sim {
namespace {

unsigned volatile& InstanceCount() {
    return *reinterpret_cast<unsigned volatile*>(NFS_AT(bss_00988EB8));
}

typedef ConnectionService* ServicePointer __attribute__((may_alias));

}  // namespace

SimConnection* SimConnection::RegisterInstance(void* storage) {
    InstanceCount() = InstanceCount() + 1u;
    return static_cast<SimConnection*>(storage);
}

void SimConnection::UnregisterInstance() {
    InstanceCount() = InstanceCount() - 1u;
}

SimConnection* SimConnection::Initialize(void* storage, const void* source) {
    return InitializeArgument(storage, source);
}

SimConnection* SimConnection::InitializeArgument(void* storage,
                                                const void* const& source) {
    SimConnection* const self = RegisterInstance(storage);
    const void* const captured =
        *reinterpret_cast<const void* const volatile*>(&source);
    self->vtable = NFS_AT(simConnectionDispatch);
    self->service = *reinterpret_cast<ServicePointer const volatile*>(captured);
    self->unknown0c = 0;
    return self;
}

void SimConnection::Destroy() {
    vtable = NFS_AT(simConnectionDispatch);
    UnregisterInstance();
}

unsigned SimConnection::Service(unsigned word) {
    return ServiceArgument(word);
}

unsigned SimConnection::ServiceArgument(const unsigned& word) {
    ConnectionService* const current = service;
    if (current == nullptr) return 0;
    ConnectionServiceTable* const table = current->table;
    const unsigned captured = *reinterpret_cast<const volatile unsigned*>(&word);
    return table->service(current, this, captured);
}

}  // namespace nfs::sim
