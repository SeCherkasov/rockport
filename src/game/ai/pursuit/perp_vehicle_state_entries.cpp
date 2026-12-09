#include "game/ai/pursuit/perp_vehicle_state_internal.h"
#include "core/hook.h"

namespace nfs::ai {
namespace {
AIPerpVehicle* FromRacer(void* part) {
    return reinterpret_cast<AIPerpVehicle*>(reinterpret_cast<unsigned>(part) - 0x758u);
}
}
__attribute__((naked, noipa)) AIPerpVehicle* NFS_THISCALL
AIPerpVehicle::Construct(AIPerpVehicle*, void*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : "i"(&PerpVehicleStateEntry::Build));
}
void NFS_THISCALL SetRacerInfo_408f70(void* part, void* info) {
    FromRacer(part)->SetRacerInfo(static_cast<PerpRacerInfo*>(info));
}
__attribute__((naked, noipa)) unsigned NFS_THISCALL
AIPerpVehicle_IsPartiallyHidden(void*, float*) {
    // Retain incoming EAX above AX for the native false reply. The output word
    // stays borrowed until the x87 branch chooses its publication path.
    asm volatile("pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "leal 8(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "subl $0x758,%%ecx\n\tpushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "addl $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\tret $4"
        : : "i"(&PerpVehicleStateEntry::Hidden));
}
unsigned NFS_THISCALL IsRacing_409500(void* part) { return FromRacer(part)->RacingState(); }
long double NFS_THISCALL GetPercentRaceComplete_409550(void* part) {
    auto* const self = reinterpret_cast<AIPerpVehicle*>(reinterpret_cast<unsigned>(part) - 0x4cu);
    return self->RaceCompletion();
}
unsigned NFS_THISCALL IsBeingPursued_416390(void* part) { return FromRacer(part)->PursuitState(); }
}  // namespace nfs::ai

NFS_BIND_CODE(0x0043cff0, nfs::ai::AIPerpVehicle::Construct);
NFS_DIAGNOSTIC_CODE(0x0043cff0, nfs::ai::AIPerpVehicle::Construct);
NFS_BIND_CODE(0x00408f70, nfs::ai::SetRacerInfo_408f70);
NFS_DIAGNOSTIC_CODE(0x00408f70, nfs::ai::SetRacerInfo_408f70);
NFS_BIND_CODE(0x00408ff0, nfs::ai::AIPerpVehicle_IsPartiallyHidden);
NFS_DIAGNOSTIC_CODE(0x00408ff0, nfs::ai::AIPerpVehicle_IsPartiallyHidden);
NFS_BIND_CODE(0x00409500, nfs::ai::IsRacing_409500);
NFS_DIAGNOSTIC_CODE(0x00409500, nfs::ai::IsRacing_409500);
NFS_BIND_CODE(0x00409550, nfs::ai::GetPercentRaceComplete_409550);
NFS_DIAGNOSTIC_CODE(0x00409550, nfs::ai::GetPercentRaceComplete_409550);
NFS_BIND_CODE(0x00416390, nfs::ai::IsBeingPursued_416390);
NFS_DIAGNOSTIC_CODE(0x00416390, nfs::ai::IsBeingPursued_416390);

namespace nfs::ai {

template <unsigned Offset>
void* NFS_THISCALL DeleteAIPerpVehicleFromInterface(void* face, unsigned flags) {
    void* const owner = static_cast<char*>(face) - Offset;
    return AIPerpVehicle::Delete(static_cast<AIPerpVehicle*>(owner), flags);
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x00433450, nfs::ai::DeleteAIPerpVehicleFromInterface<0x08u>);
NFS_DIAGNOSTIC_CODE(0x00433450, nfs::ai::DeleteAIPerpVehicleFromInterface<0x08u>);
NFS_BIND_CODE(0x00433460, nfs::ai::DeleteAIPerpVehicleFromInterface<0x4cu>);
NFS_DIAGNOSTIC_CODE(0x00433460, nfs::ai::DeleteAIPerpVehicleFromInterface<0x4cu>);
NFS_BIND_CODE(0x00433470, nfs::ai::DeleteAIPerpVehicleFromInterface<0x54u>);
NFS_DIAGNOSTIC_CODE(0x00433470, nfs::ai::DeleteAIPerpVehicleFromInterface<0x54u>);
NFS_BIND_CODE(0x00433480, nfs::ai::DeleteAIPerpVehicleFromInterface<0x758u>);
NFS_DIAGNOSTIC_CODE(0x00433480, nfs::ai::DeleteAIPerpVehicleFromInterface<0x758u>);
NFS_BIND_CODE(0x00433490, nfs::ai::DeleteAIPerpVehicleFromInterface<0x760u>);
NFS_DIAGNOSTIC_CODE(0x00433490, nfs::ai::DeleteAIPerpVehicleFromInterface<0x760u>);
NFS_BIND_CODE(0x004334a0, nfs::ai::DeleteAIPerpVehicleFromInterface<0x76cu>);
NFS_DIAGNOSTIC_CODE(0x004334a0, nfs::ai::DeleteAIPerpVehicleFromInterface<0x76cu>);
