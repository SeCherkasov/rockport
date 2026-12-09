#include "game/frontend/garage/part_style_selection_screen.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::frontend::part_style_entries {
PartStyleSelectionScreen* NFS_THISCALL Initialize(void* self, const void* setup) {
    return static_cast<PartStyleSelectionScreen*>(self)->Initialize(setup);
}
void NFS_THISCALL Destroy(void* self) {
    static_cast<PartStyleSelectionScreen*>(self)->Destroy();
}
void NFS_THISCALL Setup(void* self) {
    static_cast<PartStyleSelectionScreen*>(self)->Setup();
}
void NFS_THISCALL Header(void* self) {
    static_cast<PartStyleSelectionScreen*>(self)->RefreshHeader();
}
void NFS_THISCALL Step(void* self, int direction) {
    static_cast<PartStyleSelectionScreen*>(self)->StepStyle(direction);
}
void NotifyBorrowed(PartStyleSelectionScreen* self, const volatile unsigned* arguments) {
    self->HandleMessage(arguments);
}
void RowsBorrowed(PartStyleSelectionScreen* self, void* const volatile* wanted) {
    self->FillRows(*wanted);
}
PartStyleSelectionScreen* DeleteBorrowed(PartStyleSelectionScreen* self,
                                       const volatile unsigned* flags) {
    return self->Delete(*flags);
}

// Rows reads wanted from original S+4 after row callbacks; scalar flags and
// factory setup remain their original late incoming cells as well.
__attribute__((naked, noipa)) void NFS_THISCALL Notify(void*, unsigned, void*, void*, void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $16"
        :: "i"(&NotifyBorrowed) : "memory");
}
__attribute__((naked, noipa)) void NFS_THISCALL Rows(void*, void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        :: "i"(&RowsBorrowed) : "memory");
}
__attribute__((naked, noipa)) PartStyleSelectionScreen* NFS_THISCALL Delete(void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        :: "i"(&DeleteBorrowed) : "memory");
}
__attribute__((naked, noipa)) PartStyleSelectionScreen* Create(const void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: "i"(&PartStyleSelectionScreen::Create) : "memory");
}
} // namespace nfs::frontend::part_style_entries

#define PART_STYLE_ENTRY(address, name) \
    NFS_BIND_CODE(address, nfs::frontend::part_style_entries::name); \
    NFS_DIAGNOSTIC_CODE(address, nfs::frontend::part_style_entries::name)
PART_STYLE_ENTRY(0x007c01f0, Initialize);
PART_STYLE_ENTRY(0x007c0290, Destroy);
PART_STYLE_ENTRY(0x007c0270, Delete);
PART_STYLE_ENTRY(0x00571a40, Create);
PART_STYLE_ENTRY(0x007bd560, Notify);
PART_STYLE_ENTRY(0x007bd6e0, Setup);
PART_STYLE_ENTRY(0x007b76c0, Rows);
PART_STYLE_ENTRY(0x007b78f0, Step);
PART_STYLE_ENTRY(0x007b1f30, Header);
#undef PART_STYLE_ENTRY
