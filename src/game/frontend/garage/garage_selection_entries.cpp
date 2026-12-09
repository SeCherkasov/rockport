#include "game/frontend/screens/garage_screen.h"
#include "core/hook.h"

namespace nfs::frontend::garage_selection_entries {
void NFS_THISCALL AskTransmission(void* self) {
    static_cast<GarageScreen*>(self)->AskTransmission();
}
int NFS_THISCALL FilterCategory(void* self) {
    return static_cast<GarageScreen*>(self)->FilterCategory();
}
void* NFS_THISCALL SelectedCarRecord(void* self) {
    return static_cast<GarageScreen*>(self)->SelectedCarRecord();
}
void NFS_THISCALL Rebuild(void* self) {
    static_cast<GarageScreen*>(self)->RebuildCars();
}
void NotifyArguments(GarageScreen* self, const volatile unsigned* arguments) {
    self->HandleMessage(arguments);
}
// Two held words precede the conditional late reads from the native packet.
__attribute__((naked, noipa)) void NFS_THISCALL Notify(void*, unsigned, unsigned, unsigned, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $16"
        :: "i"(&NotifyArguments) : "memory");
}
} // namespace nfs::frontend::garage_selection_entries
#define GARAGE_ENTRY(address, name) \
    NFS_BIND_CODE(address, nfs::frontend::garage_selection_entries::name); \
    NFS_DIAGNOSTIC_CODE(address, nfs::frontend::garage_selection_entries::name)
GARAGE_ENTRY(0x007a3d50, AskTransmission);
GARAGE_ENTRY(0x007a3b80, FilterCategory);
GARAGE_ENTRY(0x007a3db0, SelectedCarRecord);
GARAGE_ENTRY(0x007bf7b0, Rebuild);
GARAGE_ENTRY(0x007c1770, Notify);
#undef GARAGE_ENTRY
