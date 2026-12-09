#include "core/original_data/shared/animation_audio_dispatch/objects.h"
#include "core/original_data/shared/camera_support_tables.h"
#include "game/sim/entity.h"
#include "core/hook.h"
#include "game/memory/legacy/memory.h"
#include "game/sim/interface_index.h"
#include "game/sim/interface_registry.h"
#include "game/sim/object_lists.h"
#include "game/memory/pools/fast_memory.h"
#include "game/containers/linked_list.h"
#include "core/opaque.h"

#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/numeric_primitives.h"
#include "core/original_data/shared/objects.h"
#include "game/sim/original_data/objects.h"

namespace nfs::sim {
namespace {
InterfaceIndex& EntityIndex() {
    return InterfaceIndex::EntityInterfaces(0u);
}
void Register(RegisteredInterface& link, void* registry, unsigned key, unsigned table) {
    link.table = ::nfs::shared::BaseInterfaceTableAddress();
    link.registry = registry;
    static_cast<InterfaceRegistry*>(registry)->Insert(key, &link);
    link.table = table;
}
void ReleaseListener(RegisteredInterface* listener) {
    listener->Release();
}
void PublishTables(Entity* entity) {
    entity->object.table = NFS_AT(rdata_008B0798, 0x108u);
    entity->object.taskInterface.table = NFS_AT(rdata_008B0798, 0x100u);
    entity->interface.link.table = NFS_AT(rdata_008B0798, 0xd8u);
    entity->listener.table = NFS_AT(rdata_008B0798, 0xbcu);
}
void* Member(Entity* entity, unsigned offset, bool constructing) {
    const unsigned base = reinterpret_cast<unsigned>(entity);
    return reinterpret_cast<void*>(constructing || base != 0u ? base + offset : 0u);
}
struct Lifetime {
    Entity* entity;
    EntityObserver* volatile allocated;
    volatile int stage;
    bool constructing;
};
void ReleaseLifetime(void* payload);
void ReleaseCredit(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    Entity* const entity = state.entity;
    switch (state.stage) {
    case 4: {
        state.stage = 3;
        EntityObserver* const allocated = state.allocated;
        if (allocated != nullptr)
            memory::FastMem::Global().Free(allocated, 0x14u, nullptr);
        break;
    }
    case 3:
        state.stage = 2;
        ReleaseListener(static_cast<RegisteredInterface*>(Member(entity, 0x38u, state.constructing)));
        break;
    case 2:
        state.stage = 1;
        static_cast<EntityInterface*>(Member(entity, 0x2cu, state.constructing))->Destroy();
        break;
    case 1:
        state.stage = 0;
        static_cast<EntityEnrollment*>(Member(entity, 0x40u, state.constructing))->Withdraw();
        break;
    case 0:
        state.stage = -1;
        entity->object.Destroy();
        break;
    }
}
void ReleaseLifetime(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    if (state.stage >= 0) {
        platform::RunWithRuntimeCleanup(ReleaseCredit, ReleaseLifetime, payload);
    }
}
void ConstructEntity(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    Entity* const entity = state.entity;
    SimObject::Initialize(entity, 4u);
    state.stage = 0;
    EntityEnrollment::Initialize(&entity->enrollment);
    state.stage = 1;
    void* const firstRegistry = entity != nullptr ? &entity->object.interfaceRegistry : nullptr;
    Register(entity->interface.link, firstRegistry, CodeAddress(0x00667bd0u),
             NFS_AT(rdata_008B0798, 0x54u));
    state.stage = 2;
    void* const secondRegistry = entity != nullptr ? &entity->object.interfaceRegistry : nullptr;
    Register(entity->listener, secondRegistry, CodeAddress(0x00402820u),
             NFS_AT(registeredInterfaceBaseDispatch));
    state.stage = 3;
    PublishTables(entity);
    entity->held = nullptr;
    auto* const observer = static_cast<EntityObserver*>(
        memory::FastMem::Global().Allocate(0x14u, nullptr));
    state.allocated = observer;
    state.stage = 4;
    if (observer != nullptr) {
        observer->Initialize(&entity->listener);
    }
    const unsigned probe = reinterpret_cast<unsigned>(entity) + 0x34u;
    state.stage = 3;
    entity->observer = observer;
    const unsigned entry = probe != 0u ? probe - 8u : 0u;
    auto& index = EntityIndex();
    unsigned count = index.count;
    if (count >= index.capacity) {
        const unsigned capacity = index.policy->grow(&index, count + 1u);
        index.Reserve(capacity);
        count = index.count;
    }
    const unsigned slot = reinterpret_cast<unsigned>(index.words) + count * 4u;
    if (slot != 0u) {
        *reinterpret_cast<volatile InterfaceIndexWord*>(slot) = entry;
        const unsigned freshCount = index.count;
        index.count = freshCount + 1u;
    } else {
        index.count = count + 1u;
    }
    state.stage = -1;
}
void DestroyEntity(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    Entity* const entity = state.entity;
    PublishTables(entity);
    void* const held = entity->held;
    state.stage = 3;
    if (held != nullptr) {
        auto* const table = reinterpret_cast<EntityInterfaceTable*>(entity->interface.link.table);
        table->release(&entity->interface, held);
        entity->held = nullptr;
    }
    EntityObserver* const observer = entity->observer;
    if (observer != nullptr) observer->table->destroy(observer, 1u);
    entity->listener.table = ::nfs::shared::BaseInterfaceTableAddress();
    void* const registry = entity->listener.registry;
    state.stage = 2;
    static_cast<InterfaceRegistry*>(registry)->Remove(&entity->listener);
    state.stage = 1;
    entity->interface.Destroy();
    entity->enrollment.Withdraw();
    state.stage = -1;
    entity->object.Destroy();
}
}  // namespace

void EntityObserver::Initialize(RegisteredInterface* target) {
    table = reinterpret_cast<EntityObserverTable*>(NFS_AT(attachmentObserverBaseDispatch));
    entries = containers::NodeList::CreateSentinel(sizeof(containers::RingValueNode));
    count = 0;
    listener = target;
}
EntityEnrollment* EntityEnrollment::Initialize(void* storage) {
    auto* const enrollment = static_cast<EntityEnrollment*>(storage);
    enrollment->inactive = 0;
    auto& lists = EntityListStorage();
    auto& pending = static_cast<volatile ObjectEntryList&>(lists.active);
    const unsigned count = pending.count;
    const unsigned capacity = pending.capacity;
    const unsigned entity = reinterpret_cast<unsigned>(enrollment) - 0x40u;
    if (count >= capacity) {
        ObjectEntryListPolicy* const policy = pending.policy;
        const unsigned requested = policy->grow(&lists.active, count + 1u);
        lists.active.Reserve(requested);
    }
    const unsigned data = reinterpret_cast<unsigned>(pending.entries);
    const unsigned current = pending.count;
    const unsigned slot = data + current * 8u;
    if (slot != 0u) {
        auto* const item = reinterpret_cast<volatile ObjectEntry*>(slot);
        item->objectWord = entity;
        item->active = 1u;
    }
    const unsigned freshCount = pending.count;
    auto& total = static_cast<volatile unsigned&>(lists.total);
    const unsigned previousTotal = total;
    total = previousTotal + 1u;
    pending.count = freshCount + 1u;
    return enrollment;
}
void EntityEnrollment::Withdraw() {
    const unsigned member = Opaque(reinterpret_cast<unsigned>(this));
    const unsigned entity = member != 0u ? member - 0x40u : 0u;
    EntityObjectLists().Remove(entity);
}
void EntityInterface::Destroy() {
    link.table = NFS_AT(rdata_008B0798, 0x54u);
    const unsigned inner = reinterpret_cast<unsigned>(this) + 8u;
    for (unsigned index = 0; index < 4u; ++index) {
        const unsigned object = inner != 0u ? inner - 8u : 0u;
        InterfaceIndex::At(&EntityIndex(), index).Remove(object);
    }
    void* const registry = link.registry;
    link.table = ::nfs::shared::BaseInterfaceTableAddress();
    static_cast<InterfaceRegistry*>(registry)->Remove(this);
}
void NFS_THISCALL EntityInterface::ReleaseStorage(void* storage) {
    static_cast<EntityInterface*>(storage)->Destroy();
}
Entity* Entity::Initialize(void* storage) {
    auto* const entity = static_cast<Entity*>(storage);
    Lifetime state{entity, nullptr, -1, true};
    platform::RunWithRuntimeCleanup(ConstructEntity, ReleaseLifetime, &state);
    return entity;
}
void Entity::Destroy() {
    Lifetime state{this, nullptr, -1, false};
    platform::RunWithRuntimeCleanup(DestroyEntity, ReleaseLifetime, &state);
}
void NFS_THISCALL Entity::ReleaseStorage(void* storage) {
    static_cast<Entity*>(storage)->Destroy();
}

// 0x006F97A0: native callers supply four-byte stack alignment.
__attribute__((force_align_arg_pointer))
void* NFS_THISCALL Entity::Delete(void* storage, unsigned flags) {
    Entity::ReleaseStorage(storage);
    if ((flags & 1) != 0 && storage != nullptr) {
        memory::FastMemFree(memory::kFastMem, storage, 0x4c, nullptr);
    }
    return storage;
}
}  // namespace nfs::sim

NFS_BIND_CODE(0x006f97a0, nfs::sim::Entity::Delete);
NFS_DIAGNOSTIC_CODE(0x006f97a0, nfs::sim::Entity::Delete);
