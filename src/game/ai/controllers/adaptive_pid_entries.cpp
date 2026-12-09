#include "game/ai/controllers/adaptive_pid.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"

namespace nfs::ai {
void* NFS_THISCALL Construct_4099e0(void* self, void* owner, void* durationBits) {
    return static_cast<AdaptivePidController*>(self)->Initialize(
        owner, reinterpret_cast<unsigned>(durationBits));
}
void NFS_THISCALL Destroy_409ad0(void* self) {
    static_cast<AdaptivePidController*>(self)->Destroy();
}
long double NFS_THISCALL AdaptivePIDControllerBase_GetOutput(void* self) {
    return static_cast<AdaptivePidController*>(self)->Output();
}
float NFS_THISCALL SaturatedRatio_409c40(void* self, float divisor) {
    return static_cast<AdaptivePidController*>(self)->SaturatedRatio(divisor);
}
AdaptivePidController* NFS_THISCALL AdaptivePidController::Delete(AdaptivePidController* self, unsigned flags) {
    self->Destroy();
    if ((flags & 1) != 0 && self != nullptr) {
        memory::FastMemFree(memory::kFastMem, self, 0xac, nullptr);
    }
    return self;
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x004099e0, nfs::ai::Construct_4099e0);
NFS_DIAGNOSTIC_CODE(0x004099e0, nfs::ai::Construct_4099e0);
NFS_BIND_CODE(0x00409ad0, nfs::ai::Destroy_409ad0);
NFS_DIAGNOSTIC_CODE(0x00409ad0, nfs::ai::Destroy_409ad0);
NFS_BIND_CODE(0x00409b40, nfs::ai::AdaptivePIDControllerBase_GetOutput);
NFS_DIAGNOSTIC_CODE(0x00409b40, nfs::ai::AdaptivePIDControllerBase_GetOutput);
NFS_BIND_CODE(0x00409c40, nfs::ai::SaturatedRatio_409c40);
NFS_DIAGNOSTIC_CODE(0x00409c40, nfs::ai::SaturatedRatio_409c40);

NFS_BIND_CODE(0x00417eb0, nfs::ai::AdaptivePidController::Delete);
NFS_DIAGNOSTIC_CODE(0x00417eb0, nfs::ai::AdaptivePidController::Delete);
