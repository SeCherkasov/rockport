#include "game/frontend/garage/rim_selection_screen.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::frontend::rim_selection_entries {

RimSelectionScreen* NFS_THISCALL Initialize(void* self, const void* setup) {
    return static_cast<RimSelectionScreen*>(self)->Initialize(setup);
}

void NFS_THISCALL Destroy(void* self) {
    static_cast<RimSelectionScreen*>(self)->Destroy();
}

void NFS_THISCALL Setup(void* self) {
    static_cast<RimSelectionScreen*>(self)->Setup();
}

void NFS_THISCALL Header(void* self) {
    static_cast<RimSelectionScreen*>(self)->RefreshHeader();
}

void NFS_THISCALL Step(void* self, int direction) {
    static_cast<RimSelectionScreen*>(self)->StepDiameter(direction);
}

unsigned NFS_THISCALL Category(void* self) {
    return static_cast<RimSelectionScreen*>(self)->CategoryFilter();
}

void NFS_THISCALL Notify(void* self, unsigned message, void* first, void* second, void* third) {
    static_cast<RimSelectionScreen*>(self)->HandleMessage(message, first, second, third);
}

void RowsBorrowed(RimSelectionScreen* self, volatile int* position) {
    self->RebuildRowsArgument(*position);
}

RimSelectionScreen* DeleteBorrowed(RimSelectionScreen* self, const volatile unsigned* flags) {
    return self->Delete(*flags);
}

// Native RebuildRows reads and rewrites true S+4 after its callbacks.
__attribute__((naked, noipa)) void NFS_THISCALL Rows(void*, int) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        ::"i"(&RowsBorrowed):"memory");
}

__attribute__((naked, noipa)) RimSelectionScreen* NFS_THISCALL Delete(void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        ::"i"(&DeleteBorrowed):"memory");
}

__attribute__((naked, noipa)) RimSelectionScreen* Create(const void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        ::"i"(&RimSelectionScreen::Create):"memory");
}

} // namespace nfs::frontend::rim_selection_entries

#define RIM_ENTRY(address, name) \
    NFS_BIND_CODE(address, nfs::frontend::rim_selection_entries::name); \
    NFS_DIAGNOSTIC_CODE(address, nfs::frontend::rim_selection_entries::name)
RIM_ENTRY(0x007c0350, Initialize);
RIM_ENTRY(0x007c03c0, Delete);
RIM_ENTRY(0x007c03e0, Destroy);
RIM_ENTRY(0x005719e0, Create);
RIM_ENTRY(0x007bdb60, Setup);
RIM_ENTRY(0x007b7dd0, Rows);
RIM_ENTRY(0x007bdae0, Step);
RIM_ENTRY(0x007b26e0, Header);
RIM_ENTRY(0x007a6e50, Category);
RIM_ENTRY(0x007c03f0, Notify);
#undef RIM_ENTRY
