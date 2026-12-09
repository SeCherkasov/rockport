#include "game/ai/vehicles/aivehiclehuman.h"
#include "core/hook.h"

namespace nfs::ai {
struct HumanVehicleLifecycleEntry {
    __attribute__((noipa)) static AIVehicleHuman* Build(AIVehicleHuman* self,
                                                       volatile unsigned& ownerWord) {
        void* const owner = reinterpret_cast<void*>(ownerWord);
        return self->Initialize(owner);
    }
    __attribute__((noipa)) static void Moment(AIVehicleHuman* self, const void* point,
                                             const volatile unsigned& radius) {
        self->SetWorldMoment(point, radius);
    }
};
__attribute__((naked, noipa)) AIVehicleHuman* NFS_THISCALL AIVehicleHuman::Construct(
    AIVehicleHuman*, void*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %c[build]\n\t"
        "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : [build] "i"(&HumanVehicleLifecycleEntry::Build) : "memory");
}
void NFS_THISCALL DestroyHumanVehicle_434fe0(AIVehicleHuman* self) { self->Destroy(); }
__attribute__((naked, noipa)) void NFS_THISCALL SetHumanWorldMoment_435130(
    void*, const void*, unsigned) {
    // Native captures point before stores, while the second original formal is
    // only read after XYZ. Borrow its true cell instead of an eager copy.
    asm volatile("leal 8(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl 8(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "subl $0x7cc,%%ecx\n\tpushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[moment]\n\taddl $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\tret $8"
        : : [moment] "i"(&HumanVehicleLifecycleEntry::Moment) : "memory");
}
}  // namespace nfs::ai
NFS_BIND_CODE(0x0043ef70, nfs::ai::AIVehicleHuman::Construct);
NFS_DIAGNOSTIC_CODE(0x0043ef70, nfs::ai::AIVehicleHuman::Construct);
NFS_BIND_CODE(0x00434fe0, nfs::ai::DestroyHumanVehicle_434fe0);
NFS_DIAGNOSTIC_CODE(0x00434fe0, nfs::ai::DestroyHumanVehicle_434fe0);
NFS_BIND_CODE(0x00435130, nfs::ai::SetHumanWorldMoment_435130);
NFS_DIAGNOSTIC_CODE(0x00435130, nfs::ai::SetHumanWorldMoment_435130);

namespace nfs::ai {

template <unsigned Offset>
void* NFS_THISCALL DeleteAIVehicleHumanFromInterface(void* face, unsigned flags) {
    void* const owner = static_cast<char*>(face) - Offset;
    return AIVehicleHuman::Delete(owner, flags);
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x004351c0, nfs::ai::DeleteAIVehicleHumanFromInterface<0x08u>);
NFS_DIAGNOSTIC_CODE(0x004351c0, nfs::ai::DeleteAIVehicleHumanFromInterface<0x08u>);
NFS_BIND_CODE(0x004351d0, nfs::ai::DeleteAIVehicleHumanFromInterface<0x4cu>);
NFS_DIAGNOSTIC_CODE(0x004351d0, nfs::ai::DeleteAIVehicleHumanFromInterface<0x4cu>);
NFS_BIND_CODE(0x004351e0, nfs::ai::DeleteAIVehicleHumanFromInterface<0x54u>);
NFS_DIAGNOSTIC_CODE(0x004351e0, nfs::ai::DeleteAIVehicleHumanFromInterface<0x54u>);
NFS_BIND_CODE(0x004351f0, nfs::ai::DeleteAIVehicleHumanFromInterface<0x758u>);
NFS_DIAGNOSTIC_CODE(0x004351f0, nfs::ai::DeleteAIVehicleHumanFromInterface<0x758u>);
NFS_BIND_CODE(0x00435200, nfs::ai::DeleteAIVehicleHumanFromInterface<0x760u>);
NFS_DIAGNOSTIC_CODE(0x00435200, nfs::ai::DeleteAIVehicleHumanFromInterface<0x760u>);
NFS_BIND_CODE(0x00435210, nfs::ai::DeleteAIVehicleHumanFromInterface<0x76cu>);
NFS_DIAGNOSTIC_CODE(0x00435210, nfs::ai::DeleteAIVehicleHumanFromInterface<0x76cu>);
NFS_BIND_CODE(0x00435220, nfs::ai::DeleteAIVehicleHumanFromInterface<0x7c4u>);
NFS_DIAGNOSTIC_CODE(0x00435220, nfs::ai::DeleteAIVehicleHumanFromInterface<0x7c4u>);
NFS_BIND_CODE(0x00435230, nfs::ai::DeleteAIVehicleHumanFromInterface<0x7ccu>);
NFS_DIAGNOSTIC_CODE(0x00435230, nfs::ai::DeleteAIVehicleHumanFromInterface<0x7ccu>);
