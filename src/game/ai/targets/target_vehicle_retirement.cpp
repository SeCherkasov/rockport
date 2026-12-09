#include "game/ai/targets/target_registry.h"
#include "core/hook.h"
#include "game/ai/original_data/objects.h"

namespace nfs::ai {

void AITarget::RemoveRegisteredVehicle(void* vehicle) {
    void** const first = *reinterpret_cast<void***>(NFS_AT_INT(
        data_0090D660, offsetof(copy::Data_0090D660, field_04)));
    void** const last = first + *reinterpret_cast<unsigned*>(NFS_AT_INT(
        data_0090D660, offsetof(copy::Data_0090D660, field_0C)));
    void** at = first;
    while (at != last && *at != vehicle) ++at;
    // Even a miss passes [last,last+1) to the existing erase provider.
    CodeAt<void NFS_THISCALL(void*, void**, void**)>(0x0041BD10)(
        reinterpret_cast<void*>(NFS_AT_INT(data_0090D660)), at, at + 1);
}

void AITarget::RetireVehicleTargets(void* vehicle) {
    auto* const head = &TargetRegistry().head;
    void* link = head->next;
    while (link != head) {
        auto* const target = TargetFromRegistryLink(link);
        if (target->vehicle == vehicle) target->Clear();
        // Clear does not change the links. Read next only after its stores.
        link = target->next;
    }
}

void AITarget::UnregisterVehicle(void* vehicle) {
    RemoveRegisteredVehicle(vehicle);
    // Erase can change the target list: take its head/sentinel afterwards.
    RetireVehicleTargets(vehicle);
}
}  // namespace nfs::ai

NFS_BIND_CODE(0x0042af60, nfs::ai::AITarget::UnregisterVehicle);
NFS_DIAGNOSTIC_CODE(0x0042af60, nfs::ai::AITarget::UnregisterVehicle);
