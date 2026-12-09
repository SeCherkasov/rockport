#include "game/frontend/career/career_rival_selection_screen.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::frontend::rival_selection_entries {
using Screen = CareerRivalSelectionScreen;

Screen* InitializeIncoming(Screen* self, volatile unsigned* setup) {
    return self->Initialize(*setup);
}
Screen* DeleteIncoming(Screen* self, const volatile unsigned char* flags) {
    return self->Delete(flags);
}
Screen* CreateIncoming(const volatile unsigned* setup) {
    return Screen::Create(*setup);
}
void NotifyIncoming(Screen* self, const volatile unsigned* arguments) {
    self->HandleMessage(arguments);
}

// Borrow the original caller cells rather than taking addresses of C++ copies.
__attribute__((naked, noipa)) Screen* NFS_THISCALL Initialize(Screen*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 :: "i"(&InitializeIncoming) : "memory");
}
void NFS_THISCALL Destroy(Screen* self) {
    self->Destroy();
}
__attribute__((naked, noipa)) Screen* NFS_THISCALL Delete(Screen*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 :: "i"(&DeleteIncoming) : "memory");
}
__attribute__((naked, noipa)) Screen* Create(void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 :: "i"(&CreateIncoming) : "memory");
}
__attribute__((naked, noipa)) void NFS_THISCALL Notify(Screen*, unsigned, unsigned, unsigned, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $16"
                 :: "i"(&NotifyIncoming) : "memory");
}
int NFS_THISCALL CountSelected(const Screen* self) {
    return self->CountSelected();
}
}  // namespace nfs::frontend::rival_selection_entries

#define RIVAL_SELECTION_ENTRY(address, name) \
    NFS_BIND_CODE(address, nfs::frontend::rival_selection_entries::name); \
    NFS_DIAGNOSTIC_CODE(address, nfs::frontend::rival_selection_entries::name)
RIVAL_SELECTION_ENTRY(0x007b9a80, Initialize);
RIVAL_SELECTION_ENTRY(0x007b9d30, Destroy);
RIVAL_SELECTION_ENTRY(0x007b9d10, Delete);
RIVAL_SELECTION_ENTRY(0x00571560, Create);
RIVAL_SELECTION_ENTRY(0x007b3cd0, Notify);
RIVAL_SELECTION_ENTRY(0x007a77c0, CountSelected);
#undef RIVAL_SELECTION_ENTRY
