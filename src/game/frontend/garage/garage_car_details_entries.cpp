#include "game/frontend/screens/garage_screen.h"
#include "core/hook.h"

namespace nfs::frontend::garage_details_entries {
void SelectBorrowed(GarageScreen* self, GarageCarRow* row, const volatile unsigned* slot) {
    self->SelectCarIncoming(row, slot);
}
// Only this native front needs a borrowed formal: slot is read after providers.
__attribute__((naked, noipa)) void NFS_THISCALL Select(void*, void*, unsigned) {
    asm volatile(
        "lea 8(%%esp),%%eax\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push 8(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\tadd $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\tret $8"
        :: "i"(&SelectBorrowed) : "memory");
}
void NFS_THISCALL Refresh(void* self, unsigned) {
    static_cast<GarageScreen*>(self)->RefreshCarSelection();
}
void NFS_THISCALL Step(void* self, int direction) {
    static_cast<GarageScreen*>(self)->StepCar(direction);
}
void NFS_THISCALL Details(void* self) {
    static_cast<GarageScreen*>(self)->PublishCarDetails();
}
} // namespace nfs::frontend::garage_details_entries

#define GARAGE_DETAILS_ENTRY(address, name) \
    NFS_BIND_CODE(address, nfs::frontend::garage_details_entries::name); \
    NFS_DIAGNOSTIC_CODE(address, nfs::frontend::garage_details_entries::name)
GARAGE_DETAILS_ENTRY(0x007ae350, Select);
GARAGE_DETAILS_ENTRY(0x007b4e20, Refresh);
GARAGE_DETAILS_ENTRY(0x007ae520, Step);
GARAGE_DETAILS_ENTRY(0x007ada50, Details);
#undef GARAGE_DETAILS_ENTRY
