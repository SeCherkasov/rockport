#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/screens/profile_selection_detail.h"
#include "core/hook.h"

namespace nfs::frontend::profile_selection_entries {
using Screen = ProfileSelectionScreen;
Screen* NFS_THISCALL Initialize(Screen* self, void* setup) {
    return self->Initialize(setup);
}
void NFS_THISCALL Destroy(Screen* self) {
    self->Destroy();
}
void NFS_THISCALL RefreshNameGroup(Screen* self) {
    self->RefreshNameGroup();
}
void NFS_THISCALL BuildProfileRows(Screen* self) {
    self->BuildProfileRows();
}
Screen* DeleteIncoming(Screen* self, const volatile unsigned char* flags) {
    return self->Delete(flags);
}
Screen* CreateIncoming(const volatile unsigned* setup) {
    return Screen::Create(*setup);
}
void DispatchIncoming(Screen* self, volatile unsigned* arguments,
                      Screen::ForwardedMessage* result) {
    *result = self->HandleMessage(arguments);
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
// Preserve the borrowed four-word incoming packet for the native tail target.
__attribute__((naked, noipa)) void NFS_THISCALL Notify(
    Screen*, unsigned, unsigned, unsigned, unsigned) {
    asm volatile("sub $8,%%esp\n\t.cfi_adjust_cfa_offset 8\n\t"
                 "lea 12(%%esp),%%eax\n\tmov %%esp,%%edx\n\t"
                 "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "add $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\t"
                 "mov (%%esp),%%ecx\n\tcmpl $0,4(%%esp)\n\t"
                 "lea 8(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
                 "jne 1f\n\tret $16\n\t1: jmp %P1"
                 :: "i"(&DispatchIncoming), "i"(&::nfs::frontend::screen_stack_entries::Switch) : "memory");
}
}  // namespace nfs::frontend::profile_selection_entries

#define PROFILE_SELECTION_ENTRY(address, name) \
    NFS_BIND_CODE(address, nfs::frontend::profile_selection_entries::name); \
    NFS_DIAGNOSTIC_CODE(address, nfs::frontend::profile_selection_entries::name)
PROFILE_SELECTION_ENTRY(0x0054f420, Initialize);
PROFILE_SELECTION_ENTRY(0x0054f4b0, Destroy);
PROFILE_SELECTION_ENTRY(0x0054f490, Delete);
PROFILE_SELECTION_ENTRY(0x005599c0, Create);
PROFILE_SELECTION_ENTRY(0x00543180, RefreshNameGroup);
PROFILE_SELECTION_ENTRY(0x00543300, BuildProfileRows);
PROFILE_SELECTION_ENTRY(0x00543280, Notify);
#undef PROFILE_SELECTION_ENTRY
