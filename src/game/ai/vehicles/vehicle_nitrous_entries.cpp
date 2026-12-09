#include "game/ai/vehicles/aivehicle.h"
#include "core/hook.h"

namespace nfs::ai {
// External IVehicleAI entry only. The operation uses the full AIVehicle owner.
void NFS_THISCALL VehicleNitrousEntry(void* part) {
    auto* const owner = reinterpret_cast<AIVehicle*>(
        static_cast<unsigned char*>(part) - 0x4c);
    owner->UpdateNitrous();
}
}  // namespace nfs::ai
NFS_BIND_CODE(0x00414db0, nfs::ai::VehicleNitrousEntry);
NFS_DIAGNOSTIC_CODE(0x00414db0, nfs::ai::VehicleNitrousEntry);
