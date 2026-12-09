#include "core/original_data/shared/registered_physics_dispatch.h"
#include "game/car/physics/vehicle_registries.h"
#include "game/car/physics/body_interfaces.h"
#include "game/array/original_data/objects.h"
#include "game/memory/scalar_deleting_storage.h"
#include "game/sim/interface_registry.h"
#include "game/containers/policy_array.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::array {
// Existing common list allocation/growth policy; no copy of that policy here.
void* NFS_THISCALL Register_6b1200(void*);
void* NFS_THISCALL Register_6b1270(void*);
}
namespace nfs::car {
namespace {
sim::RegisteredInterface* Link(void* self) {
    return static_cast<sim::RegisteredInterface*>(self);
}
void* Member(void* self) {
    return reinterpret_cast<void*>(reinterpret_cast<unsigned>(self) + 8u);
}
unsigned Remove(unsigned listAddress, void* member) {
    const unsigned owner = member == nullptr ? 0u : reinterpret_cast<unsigned>(member) - 8u;
    auto* const list = reinterpret_cast<array::Array*>(listAddress);
    return reinterpret_cast<unsigned>(list->RemoveValues(owner));
}
void* ReleaseLink(void* self) {
    auto* const registry = static_cast<sim::InterfaceRegistry*>(Link(self)->registry);
    Link(self)->table = NFS_AT(sharedUnitAndBaseInterface, 4);
    return registry->Remove(self);
}
}

struct PhysicsBodyInterfaces::Construction {
    sim::RegisteredInterface* link;
    bool simple;
    bool armed;
};

void PhysicsBodyInterfaces::RegisterMember(void* payload) {
    auto& construction = *static_cast<Construction*>(payload);
    if (construction.simple) array::Register_6b1200(Member(construction.link));
    else array::Register_6b1270(Member(construction.link));
    construction.link->table = construction.simple ? NFS_AT(simpleBodySecondaryDispatch)
                                                   : NFS_AT(registeredRigidBodyInterfaceTables);
    construction.armed = false;
}
void PhysicsBodyInterfaces::ReleaseBase(void* payload) {
    auto& construction = *static_cast<Construction*>(payload);
    if (construction.armed) {
        construction.armed = false;
        construction.link->Release();
    }
}
void* PhysicsBodyInterfaces::Construct(void* self, void* registry, bool simple) {
    auto* const link = Link(self);
    link->table = NFS_AT(sharedUnitAndBaseInterface, 4);
    link->registry = registry;
    // Resolve each literal independently; labels can be relocated.
    const unsigned identity = simple ? CodeAddress(0x00668400u)
                                     : CodeAddress(0x004039f0u);
    static_cast<sim::InterfaceRegistry*>(registry)->Insert(identity, self);
    Construction construction{link, simple, true};
    platform::RunWithRuntimeCleanup(RegisterMember, ReleaseBase, &construction);
    return self;
}
__attribute__((force_align_arg_pointer))
void* NFS_THISCALL PhysicsBodyInterfaces::ConstructSimple(void* self, void* registry) {
    return Construct(self, registry, true);
}
__attribute__((force_align_arg_pointer))
void* NFS_THISCALL PhysicsBodyInterfaces::ConstructRigid(void* self, void* registry) {
    return Construct(self, registry, false);
}
__attribute__((force_align_arg_pointer))
unsigned NFS_THISCALL PhysicsBodyInterfaces::UnregisterSimple(void* member) {
    return Remove(NFS_AT(bss_0092D5F8), member);
}
__attribute__((force_align_arg_pointer))
unsigned NFS_THISCALL PhysicsBodyInterfaces::UnregisterRigid(void* member) {
    return Remove(NFS_AT(triggerBodyRegistry), member);
}
__attribute__((force_align_arg_pointer))
unsigned NFS_THISCALL PhysicsBodyInterfaces::UnregisterSmackable(void* member) {
    return Remove(NFS_AT(bss_0092FE50), member);
}
void* NFS_THISCALL PhysicsBodyInterfaces::DestroySimple(void* self) {
    Link(self)->table = NFS_AT(simpleBodySecondaryDispatch);
    UnregisterSimple(Member(self));
    return ReleaseLink(self);
}
void* NFS_THISCALL PhysicsBodyInterfaces::DestroyRigid(void* self) {
    Link(self)->table = NFS_AT(registeredRigidBodyInterfaceTables);
    UnregisterRigid(Member(self));
    return ReleaseLink(self);
}
void* NFS_THISCALL PhysicsBodyInterfaces::DestroySmackable(void* self) {
    Link(self)->table = NFS_AT(rdata_008AC448, 0x200);
    UnregisterSmackable(Member(self));
    return ReleaseLink(self);
}
void NFS_THISCALL PhysicsBodyInterfaces::ReleaseSimple(void* self) { DestroySimple(self); }
void NFS_THISCALL PhysicsBodyInterfaces::ReleaseRigid(void* self) { DestroyRigid(self); }
void NFS_THISCALL PhysicsBodyInterfaces::ReleaseSmackable(void* self) { DestroySmackable(self); }
}  // namespace nfs::car

NFS_BIND_CODE(0x006b5700, nfs::car::PhysicsBodyInterfaces::ConstructSimple);
NFS_DIAGNOSTIC_CODE(0x006b5700, nfs::car::PhysicsBodyInterfaces::ConstructSimple);
NFS_BIND_CODE(0x006b57b0, nfs::car::PhysicsBodyInterfaces::ConstructRigid);
NFS_DIAGNOSTIC_CODE(0x006b57b0, nfs::car::PhysicsBodyInterfaces::ConstructRigid);
NFS_BIND_CODE(0x006b56d0, nfs::car::PhysicsBodyInterfaces::DestroySimple);
NFS_DIAGNOSTIC_CODE(0x006b56d0, nfs::car::PhysicsBodyInterfaces::DestroySimple);
NFS_BIND_CODE(0x006b5780, nfs::car::PhysicsBodyInterfaces::DestroyRigid);
NFS_DIAGNOSTIC_CODE(0x006b5780, nfs::car::PhysicsBodyInterfaces::DestroyRigid);
NFS_BIND_CODE(0x006b6680, nfs::car::PhysicsBodyInterfaces::DestroySmackable);
NFS_DIAGNOSTIC_CODE(0x006b6680, nfs::car::PhysicsBodyInterfaces::DestroySmackable);
NFS_BIND_CODE(0x006b14d0, nfs::car::PhysicsBodyInterfaces::UnregisterSimple);
NFS_DIAGNOSTIC_CODE(0x006b14d0, nfs::car::PhysicsBodyInterfaces::UnregisterSimple);
NFS_BIND_CODE(0x006b4f70, nfs::car::PhysicsBodyInterfaces::UnregisterSimple);
NFS_DIAGNOSTIC_CODE(0x006b4f70, nfs::car::PhysicsBodyInterfaces::UnregisterSimple);
NFS_BIND_CODE(0x006b1550, nfs::car::PhysicsBodyInterfaces::UnregisterRigid);
NFS_DIAGNOSTIC_CODE(0x006b1550, nfs::car::PhysicsBodyInterfaces::UnregisterRigid);
NFS_BIND_CODE(0x006b4f80, nfs::car::PhysicsBodyInterfaces::UnregisterRigid);
NFS_DIAGNOSTIC_CODE(0x006b4f80, nfs::car::PhysicsBodyInterfaces::UnregisterRigid);
NFS_BIND_CODE(0x006b1650, nfs::car::PhysicsBodyInterfaces::UnregisterSmackable);
NFS_DIAGNOSTIC_CODE(0x006b1650, nfs::car::PhysicsBodyInterfaces::UnregisterSmackable);
NFS_BIND_CODE(0x006b50d0, nfs::car::PhysicsBodyInterfaces::UnregisterSmackable);
NFS_DIAGNOSTIC_CODE(0x006b50d0, nfs::car::PhysicsBodyInterfaces::UnregisterSmackable);

NFS_BIND_CODE(0x006b5760,
    nfs::memory::DeleteOwnedStorage<0x006b5760, &nfs::car::PhysicsBodyInterfaces::DestroySimple>);
NFS_DIAGNOSTIC_CODE(0x006b5760,
    nfs::memory::DeleteOwnedStorage<0x006b5760, &nfs::car::PhysicsBodyInterfaces::DestroySimple>);
NFS_BIND_CODE(0x006b5810,
    nfs::memory::DeleteOwnedStorage<0x006b5810, &nfs::car::PhysicsBodyInterfaces::DestroyRigid>);
NFS_DIAGNOSTIC_CODE(0x006b5810,
    nfs::memory::DeleteOwnedStorage<0x006b5810, &nfs::car::PhysicsBodyInterfaces::DestroyRigid>);
NFS_BIND_CODE(0x006b6710,
    nfs::memory::DeleteOwnedStorage<0x006b6710, &nfs::car::PhysicsBodyInterfaces::DestroySmackable>);
NFS_DIAGNOSTIC_CODE(0x006b6710,
    nfs::memory::DeleteOwnedStorage<0x006b6710, &nfs::car::PhysicsBodyInterfaces::DestroySmackable>);
