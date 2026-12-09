#include "game/ai/vehicles/aivehicle.h"
#include "core/hook.h"

namespace nfs::ai {
struct DrivingRequestEntry {
    __attribute__((noipa)) static unsigned long long Prepare(
        AIVehicle* self, volatile unsigned& value) {
        return self->PrepareReverseOverride(value);
    }
    __attribute__((noipa)) static unsigned* Name(
        AIVehicle* self, const volatile unsigned& output) {
        return self->ReadActionName(output);
    }
};

void NFS_THISCALL OnDriving_408690(AIVehicle* self, unsigned request) {
    self->OnDriving(request);
}
unsigned NFS_THISCALL Reset_405390(AIVehicle* self) { return self->ResetDriving(); }
void NFS_THISCALL DoReverse_431cc0(AIVehicle* self) { self->RequestReverse(); }
void NFS_THISCALL DoSteering_431cd0(AIVehicle* self) { self->RequestSteering(); }
void NFS_THISCALL DoGasBrake_431ce0(AIVehicle* self) { self->RequestPedals(); }
unsigned NFS_THISCALL ClearReverseOverride_4086c0(AIVehicle* self) {
    return self->ClearReverseOverride();
}
int NFS_THISCALL IsCurrentGoal_431d90(void* interface, const unsigned* goal) {
    const auto* const self = reinterpret_cast<const AIVehicle*>(
        reinterpret_cast<unsigned>(interface) - 0x4cu);
    return self->IsCurrentGoal(goal);
}

// Preserve native's actual incoming cell through the ask callback, then tail
// transfer with that same word. EAX is current controller, EDX its held table.
__attribute__((naked, noipa)) void NFS_THISCALL SetReverseOverride_4086e0(
    void*, unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "subl $0x4c,%%ecx\n\tpushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[prepare]\n\taddl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "testl %%eax,%%eax\n\tjz 1f\n\tmovl %%eax,%%ecx\n\tjmp *12(%%edx)\n\t"
        "1: ret $4"
        : : [prepare] "i"(&DrivingRequestEntry::Prepare) : "memory");
}

__attribute__((naked, noipa)) unsigned* NFS_THISCALL GetActionName_431df0(
    AIVehicle*, unsigned*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %c[name]\n\t"
        "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : [name] "i"(&DrivingRequestEntry::Name) : "memory");
}
}  // namespace nfs::ai

NFS_BIND_CODE(0x00408690, nfs::ai::OnDriving_408690);
NFS_DIAGNOSTIC_CODE(0x00408690, nfs::ai::OnDriving_408690);
NFS_BIND_CODE(0x00405390, nfs::ai::Reset_405390);
NFS_DIAGNOSTIC_CODE(0x00405390, nfs::ai::Reset_405390);
NFS_BIND_CODE(0x00431cc0, nfs::ai::DoReverse_431cc0);
NFS_DIAGNOSTIC_CODE(0x00431cc0, nfs::ai::DoReverse_431cc0);
NFS_BIND_CODE(0x00431cd0, nfs::ai::DoSteering_431cd0);
NFS_DIAGNOSTIC_CODE(0x00431cd0, nfs::ai::DoSteering_431cd0);
NFS_BIND_CODE(0x00431ce0, nfs::ai::DoGasBrake_431ce0);
NFS_DIAGNOSTIC_CODE(0x00431ce0, nfs::ai::DoGasBrake_431ce0);
NFS_BIND_CODE(0x004086c0, nfs::ai::ClearReverseOverride_4086c0);
NFS_DIAGNOSTIC_CODE(0x004086c0, nfs::ai::ClearReverseOverride_4086c0);
NFS_BIND_CODE(0x00431d90, nfs::ai::IsCurrentGoal_431d90);
NFS_DIAGNOSTIC_CODE(0x00431d90, nfs::ai::IsCurrentGoal_431d90);
NFS_BIND_CODE(0x004086e0, nfs::ai::SetReverseOverride_4086e0);
NFS_DIAGNOSTIC_CODE(0x004086e0, nfs::ai::SetReverseOverride_4086e0);
NFS_BIND_CODE(0x00431df0, nfs::ai::GetActionName_431df0);
NFS_DIAGNOSTIC_CODE(0x00431df0, nfs::ai::GetActionName_431df0);
