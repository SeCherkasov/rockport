#include "game/car/vehicles/pvehicle.h"
#include "game/car/physics/physicsobject.h"
#include "game/ai/targets/target.h"
#include "game/containers/link_membership_registry.h"
#include "game/sim/object.h"
#include "game/memory/legacy/memory.h"
#include "core/hook.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/attrib/collections/collection_handle.h"

namespace nfs::car {

void NFS_THISCALL Destroy_67e9b0(void* self);
void NFS_THISCALL DetachKeyedLinks_6809f0(void* self);

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

using Plain67be90Fn = void NFS_THISCALL(void* self);
using Remove67be90Fn = void NFS_THISCALL(void* list, void* node);
using Delete67bf80Fn = void NFS_THISCALL(void* self, unsigned flags);
using Erase686c20Fn = void* NFS_THISCALL(void* tree, void** result,
                                         void* first, void* last);

}  // namespace

// 0x00687E40. Retire the derived resources before the existing base teardown.
void NFS_THISCALL PVehicle::Destroy(void* self) {
    auto* const pvehicle = static_cast<::nfs::car::PVehicle*>(self);
    unsigned char* const base = static_cast<unsigned char*>(self);
    unsigned char* const sub = base + 0x2c;
    unsigned char* const second = base + 0xb4;
    unsigned char* const third = base + 0xbc;
    RestoreDestructionTables(self, sub, second, third);
    ReleaseRuntimeBindings(pvehicle, self, sub);
    ReleaseOwnedContainers(self, base);
    RetireBaseInterfaces(self, base, sub, second, third);
}

void PVehicle::RestoreDestructionTables(void* self, unsigned char* sub, unsigned char* second, unsigned char* third) {
    At<unsigned>(self, 0x00) = NFS_AT(rdata_008AA940, 0x98);
    At<unsigned>(self, 0x08) = NFS_AT(rdata_008AA940, 0x90);
    At<unsigned>(sub, 0x00) = NFS_AT(rdata_008AA940);
    At<unsigned>(self, 0x38) = NFS_AT(rdata_008AA828, 0xf8);
    At<unsigned>(self, 0x40) = NFS_AT(rdata_008AA828, 0xdc);
    At<unsigned>(self, 0xac) = NFS_AT(rdata_008AA828);
    At<unsigned>(second, 0) = NFS_AT(rdata_008AA810, 0xc);
    At<unsigned>(third, 0) = NFS_AT(rdata_008AA810, 0x4);
    At<unsigned>(self, 0xc4) = NFS_AT(rdata_008AA810);
}

void PVehicle::ReleaseRuntimeBindings(PVehicle* pvehicle, void* self, unsigned char* sub) {
    Global<Plain67be90Fn*>(NFS_AT(rdata_008AA940, 0x1c))(sub);
    if (void* const owned = At<void*>(self, 0xa8)) {
        Slot<Delete67bf80Fn>(owned, 0)(owned, 1);
        At<void*>(self, 0xa8) = nullptr;
    }
    ::nfs::ai::AITarget::UnregisterVehicle(sub);
    if (void* const block = At<void*>(self, 0xe4)) {
        ::nfs::memory::FastMemFree(
            ::nfs::memory::kFastMem, block, 0x198u, nullptr);
        At<void*>(self, 0xe4) = nullptr;
    }
    ::nfs::Named<Plain67be90Fn>(&::nfs::car::DetachKeyedLinks_6809f0)(self);
    if (void* const task = pvehicle->effectsTask) {
        reinterpret_cast<::nfs::sim::SimObject*>(self)->RemoveTask(task);
        pvehicle->effectsTask = nullptr;
    }
    if (void* const held = At<void*>(self, 0x110)) {
        Slot<Plain67be90Fn>(held, 0x04)(held);
        At<void*>(self, 0x110) = nullptr;
    }
}

void PVehicle::ReleaseOwnedContainers(void* self, unsigned char* base) {
    const auto& links = static_cast<PVehicle*>(self)->physicsRegistryLink;
    void* const next = links.next;
    void* const prev = links.previous;
    At<void*>(prev, 0) = next;
    At<void*>(next, 4) = prev;
    ::nfs::containers::LinkMembershipRegistry::RemoveFirst(base + 0x38);

    unsigned char* const tree = base + 0x168;
    void* const head = At<void*>(tree, 4);
    void* erased;
    ::nfs::CodeAt<Erase686c20Fn>(0x00683290u)(tree, &erased,
                                              *static_cast<void**>(head),
                                              head);
    if (void* const again = At<void*>(tree, 4)) {
        ::nfs::memory::FastMemFree(
            ::nfs::memory::kFastMem, again, 0x18u, nullptr);
    }
    At<void*>(tree, 4) = nullptr;
    At<unsigned>(tree, 8) = 0;

}

void PVehicle::RetireBaseInterfaces(void* self, unsigned char* base, unsigned char* sub, unsigned char* second, unsigned char* third) {
    ::nfs::attrib::HandleRelease(reinterpret_cast<::nfs::attrib::CollectionHandle*>(base + 0xd0));
    At<unsigned>(third, 0) = NFS_AT(sharedUnitAndBaseInterface, __builtin_offsetof(::nfs::copy::SharedUnitAndBaseInterface, deleteCallback));
    ::nfs::CodeAt<Remove67be90Fn>(0x005d5a50u)(At<void*>(third, 4), third);
    At<unsigned>(second, 0) = NFS_AT(sharedUnitAndBaseInterface, __builtin_offsetof(::nfs::copy::SharedUnitAndBaseInterface, deleteCallback));
    ::nfs::CodeAt<Remove67be90Fn>(0x005d5a50u)(At<void*>(second, 4), second);
    ::nfs::Named<Plain67be90Fn>(&::nfs::car::Destroy_67e9b0)(base + 0xac);
    ::nfs::car::PhysicsObject::Destroy(self);
}

}  // namespace nfs::car

NFS_BIND_CODE(0x00687e40, nfs::car::PVehicle::Destroy);
NFS_DIAGNOSTIC_CODE(0x00687e40, nfs::car::PVehicle::Destroy);
