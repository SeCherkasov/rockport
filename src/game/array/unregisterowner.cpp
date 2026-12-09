#include "game/car/physics/vehicle_registries.h"
#include "game/containers/policy_array.h"

#include "core/hook.h"
#include "core/opaque.h"
#include "core/original_data/shared/objects.h"

namespace nfs::array {

// 67AF90 receives the owner's embedded interface at +D0. A null interface
// still removes null words. The known caller does not consume the reply.
void NFS_THISCALL __attribute__((force_align_arg_pointer))
UnregisterOwner(void* member) {
    void* const owner =
        member != nullptr ? static_cast<unsigned char*>(member) - 0xd0 : nullptr;
    auto* const owners = OpaqueAt<Array>(NFS_AT(vehicleBroadphaseRegistry));
    owners->RemoveValues(reinterpret_cast<unsigned>(owner));
}

}  // namespace nfs::array

NFS_BIND_CODE(0x0067af90, nfs::array::UnregisterOwner);
NFS_DIAGNOSTIC_CODE(0x0067af90, nfs::array::UnregisterOwner);
NFS_BIND_CODE(0x0067dd90, nfs::array::UnregisterOwner);
NFS_DIAGNOSTIC_CODE(0x0067dd90, nfs::array::UnregisterOwner);
