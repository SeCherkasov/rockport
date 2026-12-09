#include "game/car/lifecycle/interface_deletion.h"
#include "game/car/damage/smackabletrigger.h"
#include "game/car/legacy/class_008a98d0.h"
#include "game/car/legacy/class_008a9e7c.h"
#include "game/car/physics/physicsobject.h"
#include "game/car/vehicles/pvehicle.h"
#include "game/memory/legacy/memory.h"
#include "core/hook.h"

namespace nfs::car {

// Existing destruction boundaries retain their complete bodies and EH policy.
void NFS_THISCALL Destroy_670cf0(void* self);
void NFS_THISCALL Destroy_67be90(void* self);

// 0x00677450. Keep flags captured by value across destruction.
void* NFS_THISCALL Class_008A98D0::Delete(void* self, unsigned flags) {
    ::nfs::car::Destroy_670cf0(self);
    if ((flags & 1u) != 0 && self != nullptr) {
        ::nfs::memory::FastMemFree(
            ::nfs::memory::kFastMem, self, 0x148u, nullptr);
    }
    return self;
}

// 0x0067F7D0. Keep flags captured by value across destruction.
void* NFS_THISCALL Class_008A9E7C::Delete(void* self, unsigned flags) {
    ::nfs::car::Destroy_67be90(self);
    if ((flags & 1u) != 0 && self != nullptr) {
        ::nfs::memory::FastMemFree(
            ::nfs::memory::kFastMem, self, 0xf4u, nullptr);
    }
    return self;
}

// 0x00688630. Keep flags captured by value across destruction.
void* NFS_THISCALL PhysicsObject::Delete(void* self, unsigned flags) {
    ::nfs::car::PhysicsObject::Destroy(self);
    if ((flags & 1u) != 0 && self != nullptr) {
        ::nfs::memory::FastMemFree(
            ::nfs::memory::kFastMem, self, 0xacu, nullptr);
    }
    return self;
}

// 0x00689570. Keep flags captured by value across destruction.
void* NFS_THISCALL PVehicle::Delete(void* self, unsigned flags) {
    ::nfs::car::PVehicle::Destroy(self);
    if ((flags & 1u) != 0 && self != nullptr) {
        ::nfs::memory::FastMemFree(
            ::nfs::memory::kFastMem, self, 0x1acu, nullptr);
    }
    return self;
}

}  // namespace nfs::car


NFS_BIND_CODE(0x00677450, nfs::car::Class_008A98D0::Delete);
NFS_DIAGNOSTIC_CODE(0x00677450, nfs::car::Class_008A98D0::Delete);

NFS_BIND_CODE(0x0067f7d0, nfs::car::Class_008A9E7C::Delete);
NFS_DIAGNOSTIC_CODE(0x0067f7d0, nfs::car::Class_008A9E7C::Delete);

NFS_BIND_CODE(0x00688630, nfs::car::PhysicsObject::Delete);
NFS_DIAGNOSTIC_CODE(0x00688630, nfs::car::PhysicsObject::Delete);

NFS_BIND_CODE(0x00689570, nfs::car::PVehicle::Delete);
NFS_DIAGNOSTIC_CODE(0x00689570, nfs::car::PVehicle::Delete);

NFS_BIND_CODE(0x00670e90, nfs::car::DeleteFromInterface<0x08u, &nfs::car::Class_008A98D0::Delete>);
NFS_DIAGNOSTIC_CODE(0x00670e90, nfs::car::DeleteFromInterface<0x08u, &nfs::car::Class_008A98D0::Delete>);
NFS_BIND_CODE(0x00670ea0, nfs::car::DeleteFromInterface<0x48u, &nfs::car::Class_008A98D0::Delete>);
NFS_DIAGNOSTIC_CODE(0x00670ea0, nfs::car::DeleteFromInterface<0x48u, &nfs::car::Class_008A98D0::Delete>);
NFS_BIND_CODE(0x00670eb0, nfs::car::DeleteFromInterface<0x50u, &nfs::car::Class_008A98D0::Delete>);
NFS_DIAGNOSTIC_CODE(0x00670eb0, nfs::car::DeleteFromInterface<0x50u, &nfs::car::Class_008A98D0::Delete>);
NFS_BIND_CODE(0x00670ed0, nfs::car::DeleteFromInterface<0x58u, &nfs::car::Class_008A98D0::Delete>);
NFS_DIAGNOSTIC_CODE(0x00670ed0, nfs::car::DeleteFromInterface<0x58u, &nfs::car::Class_008A98D0::Delete>);
NFS_BIND_CODE(0x00670f30, nfs::car::DeleteFromInterface<0x68u, &nfs::car::Class_008A98D0::Delete>);
NFS_DIAGNOSTIC_CODE(0x00670f30, nfs::car::DeleteFromInterface<0x68u, &nfs::car::Class_008A98D0::Delete>);
NFS_BIND_CODE(0x0067be10, nfs::car::DeleteFromInterface<0x08u, &nfs::car::Class_008A9E7C::Delete>);
NFS_DIAGNOSTIC_CODE(0x0067be10, nfs::car::DeleteFromInterface<0x08u, &nfs::car::Class_008A9E7C::Delete>);
NFS_BIND_CODE(0x0067be20, nfs::car::DeleteFromInterface<0x2cu, &nfs::car::Class_008A9E7C::Delete>);
NFS_DIAGNOSTIC_CODE(0x0067be20, nfs::car::DeleteFromInterface<0x2cu, &nfs::car::Class_008A9E7C::Delete>);
NFS_BIND_CODE(0x0067be30, nfs::car::DeleteFromInterface<0x34u, &nfs::car::Class_008A9E7C::Delete>);
NFS_DIAGNOSTIC_CODE(0x0067be30, nfs::car::DeleteFromInterface<0x34u, &nfs::car::Class_008A9E7C::Delete>);
NFS_BIND_CODE(0x0067be40, nfs::car::DeleteFromInterface<0x40u, &nfs::car::Class_008A9E7C::Delete>);
NFS_DIAGNOSTIC_CODE(0x0067be40, nfs::car::DeleteFromInterface<0x40u, &nfs::car::Class_008A9E7C::Delete>);
NFS_BIND_CODE(0x0067be50, nfs::car::DeleteFromInterface<0x94u, &nfs::car::Class_008A9E7C::Delete>);
NFS_DIAGNOSTIC_CODE(0x0067be50, nfs::car::DeleteFromInterface<0x94u, &nfs::car::Class_008A9E7C::Delete>);
NFS_BIND_CODE(0x0067be70, nfs::car::DeleteFromInterface<0x9cu, &nfs::car::Class_008A9E7C::Delete>);
NFS_DIAGNOSTIC_CODE(0x0067be70, nfs::car::DeleteFromInterface<0x9cu, &nfs::car::Class_008A9E7C::Delete>);
NFS_BIND_CODE(0x0067be80, nfs::car::DeleteFromInterface<0xe4u, &nfs::car::Class_008A9E7C::Delete>);
NFS_DIAGNOSTIC_CODE(0x0067be80, nfs::car::DeleteFromInterface<0xe4u, &nfs::car::Class_008A9E7C::Delete>);
NFS_BIND_CODE(0x00686b30, nfs::car::DeleteFromInterface<0x08u, &nfs::car::PhysicsObject::Delete>);
NFS_DIAGNOSTIC_CODE(0x00686b30, nfs::car::DeleteFromInterface<0x08u, &nfs::car::PhysicsObject::Delete>);
NFS_BIND_CODE(0x00686b40, nfs::car::DeleteFromInterface<0x2cu, &nfs::car::PhysicsObject::Delete>);
NFS_DIAGNOSTIC_CODE(0x00686b40, nfs::car::DeleteFromInterface<0x2cu, &nfs::car::PhysicsObject::Delete>);
NFS_BIND_CODE(0x00686b50, nfs::car::DeleteFromInterface<0x38u, &nfs::car::PhysicsObject::Delete>);
NFS_DIAGNOSTIC_CODE(0x00686b50, nfs::car::DeleteFromInterface<0x38u, &nfs::car::PhysicsObject::Delete>);
NFS_BIND_CODE(0x00686bb0, nfs::car::DeleteFromInterface<0x40u, &nfs::car::PhysicsObject::Delete>);
NFS_DIAGNOSTIC_CODE(0x00686bb0, nfs::car::DeleteFromInterface<0x40u, &nfs::car::PhysicsObject::Delete>);
NFS_BIND_CODE(0x006882f0, nfs::car::DeleteFromInterface<0x08u, &nfs::car::PVehicle::Delete>);
NFS_DIAGNOSTIC_CODE(0x006882f0, nfs::car::DeleteFromInterface<0x08u, &nfs::car::PVehicle::Delete>);
NFS_BIND_CODE(0x00688300, nfs::car::DeleteFromInterface<0x2cu, &nfs::car::PVehicle::Delete>);
NFS_DIAGNOSTIC_CODE(0x00688300, nfs::car::DeleteFromInterface<0x2cu, &nfs::car::PVehicle::Delete>);
NFS_BIND_CODE(0x00688310, nfs::car::DeleteFromInterface<0x38u, &nfs::car::PVehicle::Delete>);
NFS_DIAGNOSTIC_CODE(0x00688310, nfs::car::DeleteFromInterface<0x38u, &nfs::car::PVehicle::Delete>);
NFS_BIND_CODE(0x00688320, nfs::car::DeleteFromInterface<0x40u, &nfs::car::PVehicle::Delete>);
NFS_DIAGNOSTIC_CODE(0x00688320, nfs::car::DeleteFromInterface<0x40u, &nfs::car::PVehicle::Delete>);
NFS_BIND_CODE(0x00688330, nfs::car::DeleteFromInterface<0xacu, &nfs::car::PVehicle::Delete>);
NFS_DIAGNOSTIC_CODE(0x00688330, nfs::car::DeleteFromInterface<0xacu, &nfs::car::PVehicle::Delete>);
NFS_BIND_CODE(0x00688350, nfs::car::DeleteFromInterface<0xb4u, &nfs::car::PVehicle::Delete>);
NFS_DIAGNOSTIC_CODE(0x00688350, nfs::car::DeleteFromInterface<0xb4u, &nfs::car::PVehicle::Delete>);
NFS_BIND_CODE(0x00688360, nfs::car::DeleteFromInterface<0xbcu, &nfs::car::PVehicle::Delete>);
NFS_DIAGNOSTIC_CODE(0x00688360, nfs::car::DeleteFromInterface<0xbcu, &nfs::car::PVehicle::Delete>);
