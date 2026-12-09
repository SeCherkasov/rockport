#include "game/car/physics/physicsobject.h"
#include "game/sim/object_lists.h"
#include "game/sim/object.h"
#include "game/memory/legacy/memory.h"
#include "core/hook.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/attrib/collections/collection_handle.h"

namespace nfs::stl {
void NFS_THISCALL ListClear_66dd70(void* self);
}

namespace nfs::car {

void NFS_THISCALL Destroy_682760(void* self);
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

using Plain67be90Fn = void NFS_THISCALL(void* self);
using Remove67be90Fn = void NFS_THISCALL(void* list, void* node);
using Delete67bf80Fn = void NFS_THISCALL(void* self, unsigned flags);
using Erase686c20Fn = void* NFS_THISCALL(void* tree, void** result,
                                         void* first, void* last);
using ThisArg67b650Fn = void NFS_THISCALL(void* self, void* arg);
using Release686c20Fn = void(void* handle);

}  // namespace

// 0x00686C20. Preserve callback order and fresh reads during complete teardown.
void NFS_THISCALL PhysicsObject::Destroy(void* self) {
    auto* const obj = static_cast<nfs::car::PhysicsObject*>(self);
    unsigned char* const base = static_cast<unsigned char*>(self);
    unsigned char* const sub = base + 0x2c;
    RestoreDestructionTables(self, sub);
    ReleaseRuntimeBindings(self, sub);
    ReleaseOwnedContainers(obj, base);
    RetireBaseInterfaces(self, base, sub);
}

void PhysicsObject::RestoreDestructionTables(void* self, unsigned char* sub) {
    At<unsigned>(self, 0x00) = NFS_AT(rdata_008AA518, 0x98);
    At<unsigned>(self, 0x08) = NFS_AT(rdata_008AA518, 0x90);
    At<unsigned>(sub, 0x00) = NFS_AT(rdata_008AA518);
    At<unsigned>(self, 0x38) = NFS_AT(physicsObjectInterfaceTables, 0x1c);
    At<unsigned>(self, 0x40) = NFS_AT(physicsObjectInterfaceTables);
}

void PhysicsObject::ReleaseRuntimeBindings(void* self, unsigned char* sub) {
    ::nfs::Named<Plain67be90Fn>(&::nfs::car::DetachKeyedLinks_6809f0)(self);
    reinterpret_cast<::nfs::sim::SimObject*>(self)->RemoveTask(At<void*>(self, 0x7c));
    if (void* const attached = At<void*>(sub, 0x54)) {
        Slot<ThisArg67b650Fn>(sub, 0x10)(sub, attached);
        At<void*>(sub, 0x58) = nullptr;
        At<void*>(sub, 0x54) = nullptr;
    }
    if (void* const owned = At<void*>(self, 0xa8)) {
        Slot<Delete67bf80Fn>(owned, 0)(owned, 1);
        At<void*>(self, 0xa8) = nullptr;
    }
    if (void* const service = At<void*>(self, 0x88)) {
        reinterpret_cast<::nfs::sim::SimObject*>(self)->CloseService(service);
        At<void*>(self, 0x88) = nullptr;
    }
    if (void* const block = At<void*>(self, 0x58)) {
        ::nfs::memory::FastMemFree(
            ::nfs::memory::kFastMem, block, 0x3cu, nullptr);
    }
    ::nfs::CodeAt<Release686c20Fn>(0x006f81a0u)(At<void*>(self, 0x34));

}

void PhysicsObject::ReleaseOwnedContainers(PhysicsObject* obj, unsigned char* base) {
    unsigned char* const list = base + 0x9c;
    ::nfs::Named<Plain67be90Fn>(&::nfs::stl::ListClear_66dd70)(list);
    if (void* const head = At<void*>(list, 4)) {
        ::nfs::memory::FastMemFree(
            ::nfs::memory::kFastMem, head, 0xcu, nullptr);
    }
    At<void*>(list, 4) = nullptr;

    unsigned char* const tree = base + 0x90;
    void* const head = obj->field_94;
    void* erased;
    ::nfs::CodeAt<Erase686c20Fn>(0x00683110u)(tree, &erased,
                                              *static_cast<void**>(head),
                                              head);
    if (void* const again = At<void*>(tree, 4)) {
        ::nfs::memory::FastMemFree(
            ::nfs::memory::kFastMem, again, 0x18u, nullptr);
    }
    At<void*>(tree, 4) = nullptr;
    At<unsigned>(tree, 8) = 0;

    ::nfs::attrib::HandleRelease(&obj->attributes);
    ::nfs::Named<Plain67be90Fn>(&::nfs::car::Destroy_682760)(base + 0x4c);
}

void PhysicsObject::RetireBaseInterfaces(void* self, unsigned char* base, unsigned char* sub) {
    unsigned char* const inner = base + 0x48;
    ::nfs::CodeAt<ThisArg67b650Fn>(0x0067da60u)(
        &::nfs::sim::VehicleListStorage(),
        inner != nullptr ? inner - 0x48 : nullptr);
    unsigned char* const second = base + 0x40;
    At<unsigned>(second, 0) = NFS_AT(sharedUnitAndBaseInterface, __builtin_offsetof(::nfs::copy::SharedUnitAndBaseInterface, deleteCallback));
    ::nfs::CodeAt<Remove67be90Fn>(0x005d5a50u)(At<void*>(second, 4), second);
    unsigned char* const first = base + 0x38;
    At<unsigned>(first, 0) = NFS_AT(sharedUnitAndBaseInterface, __builtin_offsetof(::nfs::copy::SharedUnitAndBaseInterface, deleteCallback));
    ::nfs::CodeAt<Remove67be90Fn>(0x005d5a50u)(At<void*>(first, 4), first);
    ::nfs::CodeAt<Plain67be90Fn>(0x0067e800u)(sub);
    reinterpret_cast<::nfs::sim::SimObject*>(self)->Destroy();
}

}  // namespace nfs::car

NFS_BIND_CODE(0x00686c20, nfs::car::PhysicsObject::Destroy);
NFS_DIAGNOSTIC_CODE(0x00686c20, nfs::car::PhysicsObject::Destroy);
