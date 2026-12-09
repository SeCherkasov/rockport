#pragma once

#include "game/sim/object.h"

namespace nfs::sim {
struct Entity;
struct EntityBindingEntries;
struct __attribute__((may_alias)) EntityInterface {
    RegisteredInterface link;
    unsigned unknown08;

    void Destroy();
    bool Retire();
    static void NFS_THISCALL ReleaseStorage(void* storage);
    bool Attach(void* object);
    bool Detach(void* object);
    void AttachPhysics(void* object);
    void DetachPhysics();

private:
    friend struct EntityBindingEntries;
    bool AttachArgument(void* const& object);
    bool DetachArgument(void*& object);
};
struct __attribute__((may_alias)) EntityEnrollment {
    unsigned char volatile inactive;

    static EntityEnrollment* Initialize(void* storage);
    void Withdraw();
};
struct __attribute__((may_alias)) EntityObserverTable {
    using DeleteEntry = void NFS_THISCALL(void*, unsigned);
    DeleteEntry* volatile destroy;
};
struct __attribute__((may_alias)) EntityObserver {
    EntityObserverTable* volatile table;
    unsigned unknown04;
    void* volatile entries;
    unsigned volatile count;
    RegisteredInterface* volatile listener;

    void Initialize(RegisteredInterface* target);
};
struct __attribute__((may_alias)) EntityInterfaceTable {
    void* unknown00;
    using AttachPhysicsEntry = void NFS_THISCALL(EntityInterface*, void*);
    AttachPhysicsEntry* volatile attachPhysics;
    using DetachPhysicsEntry = void NFS_THISCALL(EntityInterface*);
    DetachPhysicsEntry* volatile detachPhysics;
    void* unknown0c[4];
    using AttachEntry = bool NFS_THISCALL(EntityInterface*, void*);
    AttachEntry* volatile attach;
    using ReleaseEntry = void NFS_THISCALL(EntityInterface*, void*);
    ReleaseEntry* volatile release;
};
struct __attribute__((may_alias)) Entity {
    SimObject object;
    EntityInterface interface;
    RegisteredInterface listener;
    EntityEnrollment enrollment;
    unsigned char unknown41[3];
    void* volatile held;
    EntityObserver* volatile observer;

    static Entity* Initialize(void* storage);
    void Destroy();
    // Native scalar deletion: by-value flags, full storage pointer result.
    static void* NFS_THISCALL Delete(void* storage, unsigned flags);
    static void NFS_THISCALL ReleaseStorage(void* storage);
};
static_assert(sizeof(EntityInterface) == 0xc);
static_assert(sizeof(EntityEnrollment) == 1);
static_assert(sizeof(EntityObserver) == 0x14);
static_assert(offsetof(EntityObserver, entries) == 8);
static_assert(offsetof(EntityObserver, count) == 0xc);
static_assert(offsetof(EntityObserver, listener) == 0x10);
static_assert(offsetof(EntityInterfaceTable, release) == 0x20);
static_assert(offsetof(EntityInterfaceTable, attachPhysics) == 4);
static_assert(offsetof(EntityInterfaceTable, detachPhysics) == 8);
static_assert(offsetof(EntityInterfaceTable, attach) == 0x1c);
static_assert(offsetof(Entity, interface) == 0x2c);
static_assert(offsetof(Entity, listener) == 0x38);
static_assert(offsetof(Entity, enrollment) == 0x40);
static_assert(offsetof(Entity, held) == 0x44);
static_assert(offsetof(Entity, observer) == 0x48);
static_assert(sizeof(Entity) == 0x4c);
}  // namespace nfs::sim
