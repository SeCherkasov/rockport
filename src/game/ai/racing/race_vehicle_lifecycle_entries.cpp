#include "game/ai/racing/aivehicleracecar.h"
#include "core/hook.h"

namespace nfs::ai {
struct RacecarLifecycleEntry {
    __attribute__((noipa)) static AIVehicleRacecar* Build(AIVehicleRacecar* self,
                                                        volatile unsigned& ownerWord) {
        return self->Initialize(ownerWord);
    }
};
__attribute__((naked, noipa)) AIVehicleRacecar* NFS_THISCALL AIVehicleRacecar::Construct(
    AIVehicleRacecar*, void*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[build]\n\t"
        "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : [build] "i"(&RacecarLifecycleEntry::Build) : "eax", "ecx", "edx", "cc", "memory");
}
void NFS_THISCALL DestroyRacecar_433570(AIVehicleRacecar* self) { self->Destroy(); }
} // namespace nfs::ai
NFS_BIND_CODE(0x0043d330, nfs::ai::AIVehicleRacecar::Construct);
NFS_DIAGNOSTIC_CODE(0x0043d330, nfs::ai::AIVehicleRacecar::Construct);
NFS_BIND_CODE(0x00433570, nfs::ai::DestroyRacecar_433570);
NFS_DIAGNOSTIC_CODE(0x00433570, nfs::ai::DestroyRacecar_433570);

namespace nfs::ai {

template <unsigned Offset>
void* NFS_THISCALL DeleteAIVehicleRacecarFromInterface(void* face, unsigned flags) {
    void* const owner = static_cast<char*>(face) - Offset;
    return AIVehicleRacecar::Delete(owner, flags);
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x00433610, nfs::ai::DeleteAIVehicleRacecarFromInterface<0x08u>);
NFS_DIAGNOSTIC_CODE(0x00433610, nfs::ai::DeleteAIVehicleRacecarFromInterface<0x08u>);
NFS_BIND_CODE(0x00433620, nfs::ai::DeleteAIVehicleRacecarFromInterface<0x4cu>);
NFS_DIAGNOSTIC_CODE(0x00433620, nfs::ai::DeleteAIVehicleRacecarFromInterface<0x4cu>);
NFS_BIND_CODE(0x00433630, nfs::ai::DeleteAIVehicleRacecarFromInterface<0x54u>);
NFS_DIAGNOSTIC_CODE(0x00433630, nfs::ai::DeleteAIVehicleRacecarFromInterface<0x54u>);
NFS_BIND_CODE(0x00433640, nfs::ai::DeleteAIVehicleRacecarFromInterface<0x758u>);
NFS_DIAGNOSTIC_CODE(0x00433640, nfs::ai::DeleteAIVehicleRacecarFromInterface<0x758u>);
NFS_BIND_CODE(0x00433650, nfs::ai::DeleteAIVehicleRacecarFromInterface<0x760u>);
NFS_DIAGNOSTIC_CODE(0x00433650, nfs::ai::DeleteAIVehicleRacecarFromInterface<0x760u>);
NFS_BIND_CODE(0x00433660, nfs::ai::DeleteAIVehicleRacecarFromInterface<0x76cu>);
NFS_DIAGNOSTIC_CODE(0x00433660, nfs::ai::DeleteAIVehicleRacecarFromInterface<0x76cu>);
NFS_BIND_CODE(0x00433670, nfs::ai::DeleteAIVehicleRacecarFromInterface<0x7c4u>);
NFS_DIAGNOSTIC_CODE(0x00433670, nfs::ai::DeleteAIVehicleRacecarFromInterface<0x7c4u>);
