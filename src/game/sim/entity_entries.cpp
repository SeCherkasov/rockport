#include "game/sim/entity.h"
#include "game/memory/scalar_deleting_storage.h"
#include "core/hook.h"

namespace nfs::sim {
Entity* NFS_THISCALL ConstructEntity(void* storage) { return Entity::Initialize(storage); }
void NFS_THISCALL DestroyEntity(void* storage) { static_cast<Entity*>(storage)->Destroy(); }
EntityEnrollment* NFS_THISCALL EnrollEntity(void* storage) { return EntityEnrollment::Initialize(storage); }

template <unsigned Offset>
void* NFS_THISCALL DeleteEntityFromInterface(void* face, unsigned flags) {
    return Entity::Delete(static_cast<char*>(face) - Offset, flags);
}

unsigned NFS_THISCALL EntityAttachmentsFromInterface(const EntityInterface* face) {
    static_assert(offsetof(Entity, observer) - offsetof(Entity, interface) == 0x1c);
    static_assert(offsetof(EntityObserver, unknown04) == 4);
    const auto* entity = reinterpret_cast<const Entity*>(
        reinterpret_cast<const unsigned char*>(face) - offsetof(Entity, interface));
    return reinterpret_cast<unsigned>(entity->observer) + offsetof(EntityObserver, unknown04);
}

__attribute__((naked, noipa))
unsigned NFS_THISCALL EntityAttachmentsFromListener(const RegisteredInterface*) {
    static_assert(offsetof(Entity, listener) - offsetof(Entity, interface) == 0xc);
    asm volatile("subl $0xc, %%ecx\n\tjmp %P0" : : "i"(&EntityAttachmentsFromInterface) : "memory");
}


unsigned NFS_THISCALL EntityHeldObjectEntry(const EntityInterface* face) {
    static_assert(offsetof(Entity, held) - offsetof(Entity, interface) == 0x18);
    const auto* entity = reinterpret_cast<const Entity*>(
        reinterpret_cast<const unsigned char*>(face) - offsetof(Entity, interface));
    return reinterpret_cast<unsigned>(entity->held);
}
}  // namespace nfs::sim

NFS_BIND_CODE(0x006f9610, nfs::sim::ConstructEntity);
NFS_DIAGNOSTIC_CODE(0x006f9610, nfs::sim::ConstructEntity);
NFS_BIND_CODE(0x006f8430, nfs::sim::DestroyEntity);
NFS_DIAGNOSTIC_CODE(0x006f8430, nfs::sim::DestroyEntity);
NFS_BIND_CODE(0x006f77f0, nfs::sim::EnrollEntity);
NFS_DIAGNOSTIC_CODE(0x006f77f0, nfs::sim::EnrollEntity);
NFS_BIND_CODE(0x006f7d10, nfs::sim::EntityInterface::ReleaseStorage);
NFS_DIAGNOSTIC_CODE(0x006f7d10, nfs::sim::EntityInterface::ReleaseStorage);

NFS_BIND_CODE(0x006f8530, nfs::sim::DeleteEntityFromInterface<0x08u>);
NFS_DIAGNOSTIC_CODE(0x006f8530, nfs::sim::DeleteEntityFromInterface<0x08u>);
NFS_BIND_CODE(0x006f8540, nfs::sim::DeleteEntityFromInterface<0x2cu>);
NFS_DIAGNOSTIC_CODE(0x006f8540, nfs::sim::DeleteEntityFromInterface<0x2cu>);
NFS_BIND_CODE(0x006f8550, nfs::sim::DeleteEntityFromInterface<0x38u>);
NFS_DIAGNOSTIC_CODE(0x006f8550, nfs::sim::DeleteEntityFromInterface<0x38u>);

NFS_BIND_CODE(0x006f8510, nfs::sim::EntityAttachmentsFromInterface);
NFS_DIAGNOSTIC_CODE(0x006f8510, nfs::sim::EntityAttachmentsFromInterface);
NFS_BIND_CODE(0x006f8520, nfs::sim::EntityAttachmentsFromListener);
NFS_DIAGNOSTIC_CODE(0x006f8520, nfs::sim::EntityAttachmentsFromListener);

NFS_BIND_CODE(0x006f8500, nfs::sim::EntityHeldObjectEntry);
NFS_DIAGNOSTIC_CODE(0x006f8500, nfs::sim::EntityHeldObjectEntry);

NFS_BIND_CODE(0x006f7d80,
    nfs::memory::DeleteOwnedStorage<0x006f7d80, &nfs::sim::EntityInterface::ReleaseStorage>);
NFS_DIAGNOSTIC_CODE(0x006f7d80,
    nfs::memory::DeleteOwnedStorage<0x006f7d80, &nfs::sim::EntityInterface::ReleaseStorage>);
