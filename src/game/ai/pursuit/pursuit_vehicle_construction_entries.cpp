#include "game/ai/pursuit/pursuit_vehicle_construction.h"
#include "core/hook.h"

namespace nfs::ai {
__attribute__((naked, noipa)) AIVehiclePursuit* NFS_THISCALL
PursuitVehicleConstruction::Pursuit(AIVehiclePursuit*, void*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : "i"(&PursuitVehicleConstruction::BuildPursuit));
}
__attribute__((naked, noipa)) AIVehicleHelicopter* NFS_THISCALL
PursuitVehicleConstruction::Helicopter(AIVehicleHelicopter*, void*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : "i"(&PursuitVehicleConstruction::BuildHelicopter));
}
}  // namespace nfs::ai
NFS_BIND_CODE(0x0043b1c0, nfs::ai::PursuitVehicleConstruction::Pursuit);
NFS_DIAGNOSTIC_CODE(0x0043b1c0, nfs::ai::PursuitVehicleConstruction::Pursuit);
NFS_BIND_CODE(0x0043b340, nfs::ai::PursuitVehicleConstruction::Helicopter);
NFS_DIAGNOSTIC_CODE(0x0043b340, nfs::ai::PursuitVehicleConstruction::Helicopter);

namespace nfs::ai {

template <unsigned Offset>
void* NFS_THISCALL DeleteAIVehiclePursuitFromInterface(void* face, unsigned flags) {
    void* const owner = static_cast<char*>(face) - Offset;
    return AIVehiclePursuit::Delete(static_cast<AIVehiclePursuit*>(owner), flags);
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x00432460, nfs::ai::DeleteAIVehiclePursuitFromInterface<0x08u>);
NFS_DIAGNOSTIC_CODE(0x00432460, nfs::ai::DeleteAIVehiclePursuitFromInterface<0x08u>);
NFS_BIND_CODE(0x00432470, nfs::ai::DeleteAIVehiclePursuitFromInterface<0x4cu>);
NFS_DIAGNOSTIC_CODE(0x00432470, nfs::ai::DeleteAIVehiclePursuitFromInterface<0x4cu>);
NFS_BIND_CODE(0x00432480, nfs::ai::DeleteAIVehiclePursuitFromInterface<0x54u>);
NFS_DIAGNOSTIC_CODE(0x00432480, nfs::ai::DeleteAIVehiclePursuitFromInterface<0x54u>);
NFS_BIND_CODE(0x00432490, nfs::ai::DeleteAIVehiclePursuitFromInterface<0x758u>);
NFS_DIAGNOSTIC_CODE(0x00432490, nfs::ai::DeleteAIVehiclePursuitFromInterface<0x758u>);
