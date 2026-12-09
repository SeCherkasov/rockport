#include "game/ai/controllers/simple_adaptive_pid.h"

#include "core/hook.h"
#include "core/original.h"

namespace nfs::ai {

void* NFS_THISCALL Construct_409d20(void* self, unsigned owner,
    unsigned durationBits, unsigned capacity, unsigned derivativeCapacity) {
    return static_cast<SimpleAdaptivePidController*>(self)->Initialize(
        reinterpret_cast<void*>(owner), durationBits, capacity, derivativeCapacity);
}

long double NFS_THISCALL SelectRatioByMode_409d90(void* self, int index) {
    return static_cast<SimpleAdaptivePidController*>(self)->Term(index);
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x00409d20, nfs::ai::Construct_409d20);
NFS_DIAGNOSTIC_CODE(0x00409d20, nfs::ai::Construct_409d20);
NFS_BIND_CODE(0x00409d90, nfs::ai::SelectRatioByMode_409d90);
NFS_DIAGNOSTIC_CODE(0x00409d90, nfs::ai::SelectRatioByMode_409d90);
NFS_BIND_CODE(0x00416830, nfs::ai::SimpleAdaptivePidController::DeleteEntry);
NFS_DIAGNOSTIC_CODE(0x00416830, nfs::ai::SimpleAdaptivePidController::DeleteEntry);
NFS_BIND_CODE(0x00416860, nfs::ai::SimpleAdaptivePidController::DestroyEntry);
NFS_DIAGNOSTIC_CODE(0x00416860, nfs::ai::SimpleAdaptivePidController::DestroyEntry);
