#include "game/car/physics/vehicle_grid.h"

#include "game/car/physics/rigidbody.h"
#include "core/hook.h"

namespace nfs::car {

void* AddToGrid_6b5990(unsigned index, void* owner, const float* position,
                      float radius) {
    return VehicleGrid::Attach(index, owner, position, radius);
}

void NFS_THISCALL Destroy_6b5850(void* self) {
    static_cast<physics::SweepBox*>(self)->Detach();
}

void NFS_THISCALL UpdateGrid_6b7900(void* self, int* first, int* second) {
    static_cast<RigidBody*>(self)->UpdateBroadphaseArguments(first, second);
}

}  // namespace nfs::car

NFS_BIND_CODE(0x006b5990, nfs::car::AddToGrid_6b5990);
NFS_DIAGNOSTIC_CODE(0x006b5990, nfs::car::AddToGrid_6b5990);
NFS_BIND_CODE(0x006b5850, nfs::car::Destroy_6b5850);
NFS_DIAGNOSTIC_CODE(0x006b5850, nfs::car::Destroy_6b5850);
NFS_BIND_CODE(0x006b7900, nfs::car::UpdateGrid_6b7900);
NFS_DIAGNOSTIC_CODE(0x006b7900, nfs::car::UpdateGrid_6b7900);
