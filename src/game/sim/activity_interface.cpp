#include "game/sim/interface_list_storage.h"
#include "game/sim/interface_registry.h"
#include "game/sim/activity_interface.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"

namespace nfs::stl {
struct Pair;
struct PairVector;
void* FindPairByKey_5d51f0(const void*, const void*, unsigned);
Pair* NFS_THISCALL EraseRange(PairVector*, Pair*, Pair*);
}
namespace nfs::array {
void* NFS_THISCALL RegisterActivityId(void* token);
}
namespace nfs::sim {
namespace {
struct __attribute__((may_alias)) ActivityIdIndex {
    unsigned unknown00;
    unsigned char* volatile entries;
    unsigned unknown08;
    unsigned volatile count;
};
static_assert(sizeof(ActivityIdIndex) == 16);
struct Lifetime { ActivityInterface* interface; void* registry; volatile int stage; };
void ReleaseRegistration(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    if (state.stage >= 0) {
        state.stage = -1;
        state.interface->link.Release();
    }
}
void ConstructInterface(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    ActivityInterface* const interface = state.interface;
    interface->link.table = NFS_AT(sharedUnitAndBaseInterface, 4u);
    interface->link.registry = state.registry;
    static_cast<InterfaceRegistry*>(state.registry)->Insert(CodeAddress(0x004028f0u), interface);
    state.stage = 0;
    array::RegisterActivityId(const_cast<unsigned*>(&interface->identifier));
    interface->link.table = NFS_AT(rdata_008B06E8, 0x48u);
    state.stage = -1;
}
void DestroyInterface(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    ActivityInterface* const interface = state.interface;
    interface->link.table = NFS_AT(rdata_008B06E8, 0x48u);
    const unsigned identifier = interface->identifier;
    auto* const index = reinterpret_cast<ActivityIdIndex*>(NFS_AT(activityIdRegistry));
    const unsigned count = index->count;
    unsigned char* const first = index->entries;
    const unsigned lastAddress = reinterpret_cast<unsigned>(first) + count * 8u;
    state.stage = 0;
    auto* const found = static_cast<unsigned char*>(stl::FindPairByKey_5d51f0(
        first, reinterpret_cast<void*>(lastAddress), identifier));
    auto* const next = reinterpret_cast<stl::Pair*>(reinterpret_cast<unsigned>(found) + 8u);
    stl::EraseRange(reinterpret_cast<stl::PairVector*>(index),
                    reinterpret_cast<stl::Pair*>(found), next);
    void* const registry = interface->link.registry;
    state.stage = -1;
    interface->link.table = NFS_AT(sharedUnitAndBaseInterface, 4u);
    static_cast<InterfaceRegistry*>(registry)->Remove(interface);
}
}  // namespace
ActivityInterface* ActivityInterface::Initialize(void* storage, void* registry) {
    auto* const interface = static_cast<ActivityInterface*>(storage);
    Lifetime state{interface, registry, -1};
    platform::RunWithRuntimeCleanup(ConstructInterface, ReleaseRegistration, &state);
    return interface;
}
void ActivityInterface::Destroy() {
    Lifetime state{this, nullptr, -1};
    platform::RunWithRuntimeCleanup(DestroyInterface, ReleaseRegistration, &state);
}
void NFS_THISCALL ActivityInterface::ReleaseStorage(void* storage) {
    static_cast<ActivityInterface*>(storage)->Destroy();
}
}  // namespace nfs::sim
