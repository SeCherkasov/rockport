#include "core/original_data/shared/registered_physics_dispatch.h"
#include "game/ai/actions/registered_activity_tables.h"
#include "core/original_data/location.h"
#include "game/sim/vehicle_cache_interface.h"
#include "game/memory/scalar_deleting_storage.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// 0x0042E1B0 and nine copies: the destructor of a registered object. The
// vtable is set to the base class twice over -- once before the sub-object at
// +0x08 goes, once before the object takes itself out of the registry -- which
// is what MSVC emits for a class with a virtual destructor and a member of its
// own. The registry is the sorted map at +0x04, and the object is removed from
// it by its value, not by a key.
//
// Two numbers separate the copies: the first vtable and the address of the
// sub-object\'s destructor. The second vtable and the removal are the same in
// all ten, because the base class is.
//
// Both the sub-destructor and the removal are reached by address. All of them
// are ours already -- array/unregister.cpp and stl/sortedmap.cpp -- and the
// call wants what stands at the address; `OriginalAt` would mean the opposite.

namespace nfs::array {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

}  // namespace

template <auto Vtable, unsigned Member>
void NFS_THISCALL DestroyRegisteredWithTable(void* self) {
    At<unsigned>(self, 0x0) = Vtable.Address();
    using MemberFn = void NFS_THISCALL(void*);
    CodeAddress<MemberFn*>(Member)(static_cast<unsigned char*>(self) + 8);

    void* const registry = At<void*>(self, 0x4);
    At<unsigned>(self, 0x0) = NFS_AT(sharedUnitAndBaseInterface, __builtin_offsetof(::nfs::copy::SharedUnitAndBaseInterface, deleteCallback));
    using RemoveFn = void NFS_THISCALL(void*, void*);
    CodeAddress<RemoveFn*>(0x005d5a50u)(registry, self);
}

// Preserve the accepted GameplayManager client's void compatibility call.
template <unsigned Vtable, unsigned Member>
void NFS_THISCALL DestroyRegistered(void* self);

template <>
void NFS_THISCALL DestroyRegistered<0x0089187cu, 0x004258d0u>(void* self) {
    sim::VehicleCacheInterface::ReleaseStorage(self);
}

}  // namespace nfs::array

NFS_BIND_CODE(0x0042e1b0, nfs::array::DestroyRegisteredWithTable<NFS_COPY_LOCATION(pursuitInterfaceTable), 0x004257d0u>);
NFS_DIAGNOSTIC_CODE(0x0042e1b0, nfs::array::DestroyRegisteredWithTable<NFS_COPY_LOCATION(pursuitInterfaceTable), 0x004257d0u>);
NFS_BIND_CODE(0x0042e260, nfs::array::DestroyRegisteredWithTable<NFS_COPY_LOCATION(registeredAiInterfaceTables), 0x00425850u>);
NFS_DIAGNOSTIC_CODE(0x0042e260, nfs::array::DestroyRegisteredWithTable<NFS_COPY_LOCATION(registeredAiInterfaceTables), 0x00425850u>);
NFS_BIND_CODE(0x00480c30, nfs::array::DestroyRegisteredWithTable<NFS_COPY_LOCATION(rdata_008950CC, 0x30), 0x0047bd50u>);
NFS_DIAGNOSTIC_CODE(0x00480c30, nfs::array::DestroyRegisteredWithTable<NFS_COPY_LOCATION(rdata_008950CC, 0x30), 0x0047bd50u>);
NFS_BIND_CODE(0x0059c9d0, nfs::array::DestroyRegisteredWithTable<NFS_COPY_LOCATION(rdata_008A1E80, 0x8), 0x005948b0u>);
NFS_DIAGNOSTIC_CODE(0x0059c9d0, nfs::array::DestroyRegisteredWithTable<NFS_COPY_LOCATION(rdata_008A1E80, 0x8), 0x005948b0u>);
NFS_BIND_CODE(0x0067e900, nfs::array::DestroyRegisteredWithTable<NFS_COPY_LOCATION(explosionPhysicsRegistrationDispatch), 0x0067ae10u>);
NFS_DIAGNOSTIC_CODE(0x0067e900, nfs::array::DestroyRegisteredWithTable<NFS_COPY_LOCATION(explosionPhysicsRegistrationDispatch), 0x0067ae10u>);
NFS_BIND_CODE(0x0067ea40, nfs::array::DestroyRegisteredWithTable<NFS_COPY_LOCATION(smackablePhysicsRegistrationDispatch), 0x0067aec0u>);
NFS_DIAGNOSTIC_CODE(0x0067ea40, nfs::array::DestroyRegisteredWithTable<NFS_COPY_LOCATION(smackablePhysicsRegistrationDispatch), 0x0067aec0u>);


NFS_BIND_CODE(0x006b5620, nfs::array::DestroyRegisteredWithTable<NFS_COPY_LOCATION(rigidBodyCollisionRegistrationDispatch), 0x006b1450u>);
NFS_DIAGNOSTIC_CODE(0x006b5620, nfs::array::DestroyRegisteredWithTable<NFS_COPY_LOCATION(rigidBodyCollisionRegistrationDispatch), 0x006b1450u>);

NFS_BIND_CODE(0x0042e240,
    nfs::memory::DeleteOwnedStorage<0x0042e240, &nfs::array::DestroyRegisteredWithTable<NFS_COPY_LOCATION(pursuitInterfaceTable), 0x004257d0u>>);
NFS_DIAGNOSTIC_CODE(0x0042e240,
    nfs::memory::DeleteOwnedStorage<0x0042e240, &nfs::array::DestroyRegisteredWithTable<NFS_COPY_LOCATION(pursuitInterfaceTable), 0x004257d0u>>);
NFS_BIND_CODE(0x0042e2f0,
    nfs::memory::DeleteOwnedStorage<0x0042e2f0, &nfs::array::DestroyRegisteredWithTable<NFS_COPY_LOCATION(registeredAiInterfaceTables), 0x00425850u>>);
NFS_DIAGNOSTIC_CODE(0x0042e2f0,
    nfs::memory::DeleteOwnedStorage<0x0042e2f0, &nfs::array::DestroyRegisteredWithTable<NFS_COPY_LOCATION(registeredAiInterfaceTables), 0x00425850u>>);
NFS_BIND_CODE(0x00480cc0,
    nfs::memory::DeleteOwnedStorage<0x00480cc0, &nfs::array::DestroyRegisteredWithTable<NFS_COPY_LOCATION(rdata_008950CC, 0x30), 0x0047bd50u>>);
NFS_DIAGNOSTIC_CODE(0x00480cc0,
    nfs::memory::DeleteOwnedStorage<0x00480cc0, &nfs::array::DestroyRegisteredWithTable<NFS_COPY_LOCATION(rdata_008950CC, 0x30), 0x0047bd50u>>);
NFS_BIND_CODE(0x0059ca60,
    nfs::memory::DeleteOwnedStorage<0x0059ca60, &nfs::array::DestroyRegisteredWithTable<NFS_COPY_LOCATION(rdata_008A1E80, 0x8), 0x005948b0u>>);
NFS_DIAGNOSTIC_CODE(0x0059ca60,
    nfs::memory::DeleteOwnedStorage<0x0059ca60, &nfs::array::DestroyRegisteredWithTable<NFS_COPY_LOCATION(rdata_008A1E80, 0x8), 0x005948b0u>>);
NFS_BIND_CODE(0x0067e990,
    nfs::memory::DeleteOwnedStorage<0x0067e990, &nfs::array::DestroyRegisteredWithTable<NFS_COPY_LOCATION(explosionPhysicsRegistrationDispatch), 0x0067ae10u>>);
NFS_DIAGNOSTIC_CODE(0x0067e990,
    nfs::memory::DeleteOwnedStorage<0x0067e990, &nfs::array::DestroyRegisteredWithTable<NFS_COPY_LOCATION(explosionPhysicsRegistrationDispatch), 0x0067ae10u>>);
NFS_BIND_CODE(0x0067ead0,
    nfs::memory::DeleteOwnedStorage<0x0067ead0, &nfs::array::DestroyRegisteredWithTable<NFS_COPY_LOCATION(smackablePhysicsRegistrationDispatch), 0x0067aec0u>>);
NFS_DIAGNOSTIC_CODE(0x0067ead0,
    nfs::memory::DeleteOwnedStorage<0x0067ead0, &nfs::array::DestroyRegisteredWithTable<NFS_COPY_LOCATION(smackablePhysicsRegistrationDispatch), 0x0067aec0u>>);
NFS_BIND_CODE(0x006b56b0,
    nfs::memory::DeleteOwnedStorage<0x006b56b0, &nfs::array::DestroyRegisteredWithTable<NFS_COPY_LOCATION(rigidBodyCollisionRegistrationDispatch), 0x006b1450u>>);
NFS_DIAGNOSTIC_CODE(0x006b56b0,
    nfs::memory::DeleteOwnedStorage<0x006b56b0, &nfs::array::DestroyRegisteredWithTable<NFS_COPY_LOCATION(rigidBodyCollisionRegistrationDispatch), 0x006b1450u>>);
