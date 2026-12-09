#include "game/car/damage/smackabletrigger.h"
#include "game/car/parts/draw_vehicle_part_trigger_creation.h"
#include "core/hook.h"

namespace nfs::car {

void DrawVehicle_Part::TriggerInterface::Build(void* argument) {
    auto* const part = reinterpret_cast<DrawVehicle_Part*>(
        reinterpret_cast<unsigned>(this) -
        offsetof(DrawVehicle_Part, registrationTable));
    DrawVehicle_Part::UpdateTriggerEntry(part, argument);
}

void DrawVehicle_Part::TriggerInterface::DisableWhenRequested(
    const volatile unsigned char* enabled) {
    // The base update can change the original flag word or replace the trigger.
    // Read both only after it returns; a nonzero flag never reads the pointer.
    if (*enabled != 0) return;
    void* const currentTrigger = trigger;
    if (currentTrigger != nullptr) static_cast<SmackableTrigger*>(currentTrigger)->Disable();
}

struct DrawVehicleTriggerCreationEntries {
    __attribute__((used, noipa, force_align_arg_pointer))
    static void Run(DrawVehicle_Part::TriggerInterface* face,
                    void* argument, const volatile unsigned char* enabled) {
        asm volatile("" : "+r"(face), "+r"(argument) :: "memory");
        face->Build(argument);
        face->DisableWhenRequested(enabled);
    }
};

// Hold native S+4 before any callback. Only the low byte of original S+8 is
// borrowed: it must remain fresh after UpdateTrigger. The helper has a private
// aligned C++ boundary and never treats the native incoming stack as aligned.
__attribute__((naked)) void NFS_THISCALL
DrawVehicle_Part::TriggerInterface::Create(TriggerInterface*, void*, unsigned char) {
    asm volatile("movl 4(%%esp), %%eax\n\t"
                 "leal 8(%%esp), %%edx\n\t"
                 "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %c[run]\n\t"
                 "addl $12, %%esp\n\t.cfi_adjust_cfa_offset -12\n\t"
                 "ret $8"
                 : : [run] "i"(&DrawVehicleTriggerCreationEntries::Run) : "memory");
}

}  // namespace nfs::car

NFS_BIND_CODE(0x006a3b70, nfs::car::DrawVehicle_Part::TriggerInterface::Create);
NFS_DIAGNOSTIC_CODE(0x006a3b70, nfs::car::DrawVehicle_Part::TriggerInterface::Create);
