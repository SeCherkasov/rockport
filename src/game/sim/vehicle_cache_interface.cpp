#include "game/sim/interface_list_storage.h"
#include "game/ai/actions/registered_activity_tables.h"
#include "game/sim/vehicle_cache_interface.h"
#include "game/sim/interface_registry.h"

#include "game/array/erase.h"
#include "game/array/wordvector.h"
#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"

namespace nfs::sim {
namespace {
struct __attribute__((may_alias)) MembershipList {
    unsigned volatile table;
    unsigned volatile storage;
    unsigned volatile capacity;
    unsigned volatile count;
};
static_assert(sizeof(MembershipList) == 0x10);
typedef unsigned RawWord __attribute__((may_alias));
MembershipList& Members() {
    return *reinterpret_cast<MembershipList*>(NFS_AT(vehicleCacheMembershipRegistry));
}
volatile RawWord& Word(unsigned address) {
    return *reinterpret_cast<volatile RawWord*>(address);
}
struct Construction {
    VehicleCacheInterface* link;
    void* registry;
    volatile int stage;
};
void ReleaseUnfinished(void* payload) {
    auto& construction = *static_cast<Construction*>(payload);
    if (construction.stage >= 0) {
        construction.stage = -1;
        construction.link->RegisteredInterface::Release();
    }
}
void Construct(void* payload) {
    auto& construction = *static_cast<Construction*>(payload);
    auto* const link = construction.link;
    void* const registry = construction.registry;
    link->table = NFS_AT(sharedUnitAndBaseInterface, 4u);
    link->registry = registry;
    static_cast<InterfaceRegistry*>(registry)->Insert(VehicleCacheInterface::Key(), link);
    construction.stage = 0;
    VehicleCacheInterface::RegisterMembership(link->MembershipToken());
    link->table = NFS_AT(registeredAiInterfaceTables, offsetof(::nfs::copy::RegisteredAiInterfaceTables, vehicleCache));
    construction.stage = -1;
}
}  // namespace
unsigned VehicleCacheInterface::Key() { return CodeAddress(0x00404030u); }
VehicleCacheInterface* VehicleCacheInterface::Initialize(void* storage, void* registry) {
    Construction construction{static_cast<VehicleCacheInterface*>(storage), registry, -1};
    platform::RunWithRuntimeCleanup(Construct, ReleaseUnfinished, &construction);
    return construction.link;
}
void* VehicleCacheInterface::RegisterMembership(void* token) {
    const unsigned address = reinterpret_cast<unsigned>(token);
    const unsigned entry = address != 0u ? address - 8u : 0u;
    auto& members = Members();
    unsigned count = members.count;
    const unsigned capacity = members.capacity;
    if (count >= capacity) {
        const unsigned table = members.table;
        using Grow = unsigned NFS_THISCALL(void*, unsigned);
        auto* const grow = *reinterpret_cast<Grow* const volatile*>(table + 0xcu);
        const unsigned wanted = grow(&members, count + 1u);
        array::WordVecReserve(
            reinterpret_cast<array::wordvecdetail::WordVec*>(&members), wanted);
        count = members.count;
    }
    const unsigned storage = members.storage;
    const unsigned slot = storage + count * 4u;
    if (slot != 0u) {
        Word(slot) = entry;
        const unsigned freshCount = members.count;
        members.count = freshCount + 1u;
    } else {
        members.count = count + 1u;
    }
    return token;
}
unsigned* VehicleCacheInterface::ReleaseMembership(void* token) {
    const unsigned address = reinterpret_cast<unsigned>(token);
    const unsigned target = address != 0u ? address - 8u : 0u;
    auto& members = Members();
    unsigned storage = members.storage;
    const unsigned count = members.count;
    const unsigned end = storage + count * 4u;
    unsigned hole = storage;
    while (hole != end && Word(hole) != target) hole += 4u;
    if (hole != end) {
        for (unsigned cursor = hole + 4u; cursor != end; cursor += 4u) {
            const unsigned value = Word(cursor);
            if (value != target) {
                Word(hole) = value;
                // Native reloads storage only after a kept word is published.
                storage = members.storage;
                hole += 4u;
            }
        }
    }
    const unsigned freshCount = members.count;
    const unsigned freshEnd = storage + freshCount * 4u;
    auto* const result = reinterpret_cast<unsigned*>(hole);
    if (hole != freshEnd)
        return CodeAt<decltype(array::EraseRange)>(0x0041dff0u)(
            &members, result, reinterpret_cast<unsigned*>(freshEnd));
    return result;
}
void* VehicleCacheInterface::Release() {
    table = NFS_AT(registeredAiInterfaceTables, offsetof(::nfs::copy::RegisteredAiInterfaceTables, vehicleCache));
    ReleaseMembership(MembershipToken());
    void* const capturedRegistry = registry;
    table = NFS_AT(sharedUnitAndBaseInterface, 4u);
    return static_cast<InterfaceRegistry*>(capturedRegistry)->Remove(this);
}
void NFS_THISCALL VehicleCacheInterface::ReleaseStorage(void* storage) {
    static_cast<VehicleCacheInterface*>(storage)->Release();
}
VehicleCacheInterface* VehicleCacheInterface::Delete(unsigned flags) {
    volatile unsigned ownFlags = flags;
    return DeleteArgument(ownFlags);
}
VehicleCacheInterface* VehicleCacheInterface::DeleteArgument(const volatile unsigned& flags) {
    Release();
    const unsigned char captured = *reinterpret_cast<const volatile unsigned char*>(&flags);
    if ((captured & 1u) != 0u) memory::runtime::Release(this);
    return this;
}
}  // namespace nfs::sim
