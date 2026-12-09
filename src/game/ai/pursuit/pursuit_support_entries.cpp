#include "game/ai/pursuit/aipursuit.h"

#include "core/hook.h"
#include "core/original.h"

namespace nfs::ai {

void* NFS_THISCALL GetSupportAttrib_418ee0(void* self) {
    return static_cast<AIPursuit*>(self)->GetSupportAttributes();
}

void* NFS_THISCALL AIPursuit_RequestGroundSupport(void* self) {
    auto* const pursuit = reinterpret_cast<AIPursuit*>(
        reinterpret_cast<unsigned>(self) - 0x48u);
    return pursuit->RequestGroundSupport();
}

void NFS_THISCALL AIPursuit_RemoveUnwantedVehicles(void* self) {
    static_cast<AIPursuit*>(self)->RemoveUnwantedVehicles();
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x00418ee0, nfs::ai::GetSupportAttrib_418ee0);
NFS_DIAGNOSTIC_CODE(0x00418ee0, nfs::ai::GetSupportAttrib_418ee0);
NFS_BIND_CODE(0x00419680, nfs::ai::AIPursuit_RequestGroundSupport);
NFS_DIAGNOSTIC_CODE(0x00419680, nfs::ai::AIPursuit_RequestGroundSupport);
NFS_BIND_CODE(0x0042b820, nfs::ai::AIPursuit_RemoveUnwantedVehicles);
NFS_DIAGNOSTIC_CODE(0x0042b820, nfs::ai::AIPursuit_RemoveUnwantedVehicles);
