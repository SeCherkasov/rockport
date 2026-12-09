#include "game/ai/vehicles/aivehiclepid.h"

#include "core/hook.h"
#include "core/opaque.h"
#include "game/memory/pools/fast_memory.h"
#include "game/ai/original_data/objects.h"

namespace nfs::ai {

void SteeringPidController::Initialize(void* owner, unsigned durationWord) {
    controller.Initialize(owner, durationWord);
    static_cast<volatile AdaptivePidController&>(controller).vtable =
        NFS_AT(rdata_00890DE8, 0xc);
    for (volatile unsigned& word : mixedSteeringWords) {
        word = 0;
    }
}

SteeringPidController* NFS_THISCALL ConstructSteeringPidController(
    SteeringPidController* self, void* owner, unsigned durationWord) {
    self->Initialize(owner, durationWord);
    return self;
}

void SteeringPidController::Destroy() {
    static_cast<volatile AdaptivePidController&>(controller).vtable =
        NFS_AT(rdata_00890DE8, 0xc);
    controller.Destroy();
}

void NFS_THISCALL SteeringPidController::DestroyEntry(SteeringPidController* self) {
    self->Destroy();
}

SteeringPidController* SteeringPidController::DeleteIncoming(
    SteeringPidController* self, const volatile unsigned char* flags) {
    self->Destroy();
    if ((*flags & 1u) != 0u && Opaque(self) != nullptr) {
        memory::FastMem::Global().Free(self, sizeof(SteeringPidController), nullptr);
    }
    return self;
}

SteeringPidController* NFS_THISCALL SteeringPidController::DeleteEntry(
    SteeringPidController*, unsigned) {
    asm volatile(
        "lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "lea 8(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : "i"(&DeleteIncoming) : "memory");
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x00409e00, nfs::ai::ConstructSteeringPidController);
NFS_DIAGNOSTIC_CODE(0x00409e00, nfs::ai::ConstructSteeringPidController);
NFS_BIND_CODE(0x004168c0, nfs::ai::SteeringPidController::DeleteEntry);
NFS_DIAGNOSTIC_CODE(0x004168c0, nfs::ai::SteeringPidController::DeleteEntry);
NFS_BIND_CODE(0x004168f0, nfs::ai::SteeringPidController::DestroyEntry);
NFS_DIAGNOSTIC_CODE(0x004168f0, nfs::ai::SteeringPidController::DestroyEntry);
