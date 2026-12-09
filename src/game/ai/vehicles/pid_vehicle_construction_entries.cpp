#include "game/ai/vehicles/aivehiclepid.h"
#include "core/hook.h"

namespace nfs::ai {
void NFS_THISCALL ResetPidVehicle_4097a0(AIVehiclePid*);
__attribute__((naked, noipa)) AIVehiclePid* NFS_THISCALL
AIVehiclePid::Construct(AIVehiclePid*, void*, unsigned, unsigned, unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $16"
        : : "i"(&PidVehicleConstructionEntry::Build));
}
}  // namespace nfs::ai
NFS_BIND_CODE(0x0043ada0, nfs::ai::AIVehiclePid::Construct);
NFS_DIAGNOSTIC_CODE(0x0043ada0, nfs::ai::AIVehiclePid::Construct);
NFS_BIND_CODE(0x004097a0, nfs::ai::ResetPidVehicle_4097a0);
NFS_DIAGNOSTIC_CODE(0x004097a0, nfs::ai::ResetPidVehicle_4097a0);

namespace nfs::ai {

template <unsigned Offset>
void* NFS_THISCALL DeleteAIVehiclePidFromInterface(void* face, unsigned flags) {
    void* const owner = static_cast<char*>(face) - Offset;
    return AIVehiclePid::Delete(static_cast<AIVehiclePid*>(owner), flags);
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x00432150, nfs::ai::DeleteAIVehiclePidFromInterface<0x08u>);
NFS_DIAGNOSTIC_CODE(0x00432150, nfs::ai::DeleteAIVehiclePidFromInterface<0x08u>);
NFS_BIND_CODE(0x00432160, nfs::ai::DeleteAIVehiclePidFromInterface<0x4cu>);
NFS_DIAGNOSTIC_CODE(0x00432160, nfs::ai::DeleteAIVehiclePidFromInterface<0x4cu>);
NFS_BIND_CODE(0x00432170, nfs::ai::DeleteAIVehiclePidFromInterface<0x54u>);
NFS_DIAGNOSTIC_CODE(0x00432170, nfs::ai::DeleteAIVehiclePidFromInterface<0x54u>);
