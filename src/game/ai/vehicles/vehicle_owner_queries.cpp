#include "game/ai/vehicles/aivehicle.h"
#include "core/hook.h"

namespace nfs::ai {

void* AIVehicle::GetVehicleOwner() const {
    return field_34;
}

void* AIVehicle::GetVehicleInterface() const {
    return field_48;
}

// The installed IVehicleAI tables share the AIVehicle prefix in every
// derived vehicle. Native ECX names the table word at vehicle+0x4c.
__attribute__((noipa))
void* NFS_THISCALL AIVehicle::GetOwnerFromVehicleAI(void* vehicleAI) {
    const auto* const vehicle = reinterpret_cast<const AIVehicle*>(
        static_cast<const unsigned char*>(vehicleAI) - offsetof(AIVehicle, pad_4c));
    return vehicle->GetVehicleOwner();
}

__attribute__((noipa))
void* NFS_THISCALL AIVehicle::GetVehicleFromVehicleAI(void* vehicleAI) {
    const auto* const vehicle = reinterpret_cast<const AIVehicle*>(
        static_cast<const unsigned char*>(vehicleAI) - offsetof(AIVehicle, pad_4c));
    return vehicle->GetVehicleInterface();
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x004052f0, nfs::ai::AIVehicle::GetOwnerFromVehicleAI);
NFS_DIAGNOSTIC_CODE(0x004052f0, nfs::ai::AIVehicle::GetOwnerFromVehicleAI);
NFS_BIND_CODE(0x00405300, nfs::ai::AIVehicle::GetVehicleFromVehicleAI);
NFS_DIAGNOSTIC_CODE(0x00405300, nfs::ai::AIVehicle::GetVehicleFromVehicleAI);
