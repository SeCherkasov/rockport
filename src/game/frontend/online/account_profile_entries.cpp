#include "game/frontend/online/account_profile_screen.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::frontend::account_profile_entries {
using Screen = OnlineAccountProfileScreen;
Screen* NFS_THISCALL Initialize(Screen* self, void* setup) {
    return self->Initialize(setup);
}
void NFS_THISCALL BuildNameInput(Screen* self) {
    self->BuildNameInput();
}
void NFS_THISCALL Destroy(Screen* self) {
    self->Destroy();
}
Screen* DeleteIncoming(Screen* self, const volatile unsigned char* flags) {
    return self->Delete(flags);
}
void NotifyIncoming(Screen* self, volatile unsigned* arguments) {
    self->HandleMessage(arguments);
}
Screen* CreateIncoming(const volatile unsigned* setup) {
    return Screen::Create(*setup);
}

// Scalar flags are read only after destruction; the original input cell is borrowed.
#define PROFILE_BORROW_ONE(result, name, target) \
    __attribute__((naked, noipa)) result NFS_THISCALL name(Screen*, unsigned) { \
        asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t" \
                     "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t" \
                     "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4" \
                     :: "i"(&target) : "memory"); \
    }
PROFILE_BORROW_ONE(Screen*, Delete, DeleteIncoming)
#undef PROFILE_BORROW_ONE

__attribute__((naked, noipa)) void NFS_THISCALL Notify(
    Screen*, unsigned, unsigned, unsigned, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $16"
                 :: "i"(&NotifyIncoming) : "memory");
}
__attribute__((naked, noipa)) Screen* Create(void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 :: "i"(&CreateIncoming) : "memory");
}
}  // namespace nfs::frontend::account_profile_entries

#define PROFILE_ENTRY(address, name) \
    NFS_BIND_CODE(address, nfs::frontend::account_profile_entries::name); \
    NFS_DIAGNOSTIC_CODE(address, nfs::frontend::account_profile_entries::name)
PROFILE_ENTRY(0x00535610, Initialize);
PROFILE_ENTRY(0x00535670, Destroy);
PROFILE_ENTRY(0x0054a830, Delete);
PROFILE_ENTRY(0x005356e0, Create);
PROFILE_ENTRY(0x00521ad0, BuildNameInput);
PROFILE_ENTRY(0x00554430, Notify);
#undef PROFILE_ENTRY
