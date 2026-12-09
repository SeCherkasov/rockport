#include "game/ai/pursuit/aivehiclehelicopter.h"
#include "core/hook.h"

namespace nfs::ai {
// Each bridge borrows ESP+4 before adding its own outgoing words. The
// complete incoming cells survive callback writes and the callee RET width.
unsigned char NFS_THISCALL AIVehicleHelicopter::StartPath(void*, const void*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[run]\n\t"
        "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        :: [run] "i" (&ExecuteStartPath) : "eax", "ecx", "edx", "memory", "cc");
}
void NFS_THISCALL AIVehicleHelicopter::SteerToNavigation(void*, void*, float, unsigned, unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[run]\n\t"
        "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $16"
        :: [run] "i" (&ExecuteNavigation) : "eax", "ecx", "edx", "memory", "cc");
}
unsigned char NFS_THISCALL AIVehicleHelicopter::CheckHeightSheets(AIVehicleHelicopter*,
    const float*, const float*, const float*, float*, float*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[run]\n\t"
        "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $20"
        :: [run] "i" (&ExecuteHeightSheets) : "eax", "ecx", "edx", "memory", "cc");
}
void NFS_THISCALL AIVehicleHelicopter::BurnFuel(AIVehicleHelicopter*, unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[run]\n\t"
        "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        :: [run] "i" (&ExecuteFuel) : "eax", "ecx", "edx", "memory", "cc");
}
}

NFS_BIND_CODE(0x00409950, nfs::ai::AIVehicleHelicopter::StartPath);
NFS_DIAGNOSTIC_CODE(0x00409950, nfs::ai::AIVehicleHelicopter::StartPath);
NFS_BIND_CODE(0x00417340, nfs::ai::AIVehicleHelicopter::SteerToNavigation);
NFS_DIAGNOSTIC_CODE(0x00417340, nfs::ai::AIVehicleHelicopter::SteerToNavigation);
NFS_BIND_CODE(0x00417490, nfs::ai::AIVehicleHelicopter::CheckHeightSheets);
NFS_DIAGNOSTIC_CODE(0x00417490, nfs::ai::AIVehicleHelicopter::CheckHeightSheets);
NFS_BIND_CODE(0x00423510, nfs::ai::AIVehicleHelicopter::BurnFuel);
NFS_DIAGNOSTIC_CODE(0x00423510, nfs::ai::AIVehicleHelicopter::BurnFuel);

namespace nfs::ai {

template <unsigned Offset>
void* NFS_THISCALL DeleteAIVehicleHelicopterFromInterface(void* face, unsigned flags) {
    void* const owner = static_cast<char*>(face) - Offset;
    return AIVehicleHelicopter::Delete(owner, flags);
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x00432610, nfs::ai::DeleteAIVehicleHelicopterFromInterface<0x08u>);
NFS_DIAGNOSTIC_CODE(0x00432610, nfs::ai::DeleteAIVehicleHelicopterFromInterface<0x08u>);
NFS_BIND_CODE(0x00432620, nfs::ai::DeleteAIVehicleHelicopterFromInterface<0x4cu>);
NFS_DIAGNOSTIC_CODE(0x00432620, nfs::ai::DeleteAIVehicleHelicopterFromInterface<0x4cu>);
NFS_BIND_CODE(0x00432630, nfs::ai::DeleteAIVehicleHelicopterFromInterface<0x54u>);
NFS_DIAGNOSTIC_CODE(0x00432630, nfs::ai::DeleteAIVehicleHelicopterFromInterface<0x54u>);
NFS_BIND_CODE(0x00432640, nfs::ai::DeleteAIVehicleHelicopterFromInterface<0x758u>);
NFS_DIAGNOSTIC_CODE(0x00432640, nfs::ai::DeleteAIVehicleHelicopterFromInterface<0x758u>);
NFS_BIND_CODE(0x00432650, nfs::ai::DeleteAIVehicleHelicopterFromInterface<0x7a4u>);
NFS_DIAGNOSTIC_CODE(0x00432650, nfs::ai::DeleteAIVehicleHelicopterFromInterface<0x7a4u>);

namespace nfs::ai {
__attribute__((naked, noipa))
void NFS_THISCALL SetStrafeToDestination(AIVehicleHelicopter::FlightInterface*, unsigned char) {
    asm volatile("movb 4(%%esp), %%al\n\tmovb %%al, %c0(%%ecx)\n\tret $4"
                 :: "i"(offsetof(AIVehicleHelicopter::FlightInterface, strafeEnabled)));
}
}  // namespace nfs::ai

NFS_BIND_CODE(0x004325a0, nfs::ai::SetStrafeToDestination);
NFS_DIAGNOSTIC_CODE(0x004325a0, nfs::ai::SetStrafeToDestination);
NFS_BIND_CODE(0x00693df0, nfs::ai::SetStrafeToDestination);
NFS_DIAGNOSTIC_CODE(0x00693df0, nfs::ai::SetStrafeToDestination);
