#include "game/frontend/online/account_registration_screen.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::frontend::account_registration_entries {
using Screen = OnlineAccountRegistrationScreen;
Screen* NFS_THISCALL Initialize(Screen* self, void* setup) {
    return self->Initialize(setup);
}
void NFS_THISCALL Destroy(Screen* self) {
    self->Destroy();
}
Screen* DeleteIncoming(Screen* self, const volatile unsigned char* flags) {
    return self->Delete(flags);
}
void RowsIncoming(Screen* self, volatile unsigned* record) {
    self->BuildRows(record);
}
bool ValidateIncoming(Screen* self, const volatile unsigned* record) {
    return self->ValidateEnteredFields(record);
}
void NotifyIncoming(Screen* self, volatile unsigned* arguments) {
    self->HandleMessage(arguments);
}
Screen* CreateIncoming(const volatile unsigned* setup) {
    return Screen::Create(*setup);
}

// These fronts borrow actual writable input storage. Rows reuse its record
// word as allocation storage; validation and factory read their word late.
#define REGISTRATION_BORROW_ONE(result, name, target) \
    __attribute__((naked, noipa)) result NFS_THISCALL name(Screen*, unsigned) { \
        asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t" \
                     "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t" \
                     "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4" \
                     :: "i"(&target) : "memory"); \
    }
REGISTRATION_BORROW_ONE(Screen*, Delete, DeleteIncoming)
REGISTRATION_BORROW_ONE(void, BuildRows, RowsIncoming)
REGISTRATION_BORROW_ONE(bool, Validate, ValidateIncoming)
#undef REGISTRATION_BORROW_ONE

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
}  // namespace nfs::frontend::account_registration_entries

#define REGISTRATION_ENTRY(address, name) \
    NFS_BIND_CODE(address, nfs::frontend::account_registration_entries::name); \
    NFS_DIAGNOSTIC_CODE(address, nfs::frontend::account_registration_entries::name)
REGISTRATION_ENTRY(0x00535520, Initialize);
REGISTRATION_ENTRY(0x005355d0, Destroy);
REGISTRATION_ENTRY(0x005355b0, Delete);
REGISTRATION_ENTRY(0x00535680, Create);
REGISTRATION_ENTRY(0x00521790, BuildRows);
REGISTRATION_ENTRY(0x00512c90, Validate);
REGISTRATION_ENTRY(0x00554190, Notify);
#undef REGISTRATION_ENTRY
