#include "game/frontend/online/ea_login_screen.h"
#include "core/original.h"
#include "core/hook.h"

namespace nfs::frontend::ea_login_entries {
OnlineEALoginScreen* NFS_THISCALL Initialize(void* screen, void* setup) {
    return static_cast<OnlineEALoginScreen*>(screen)->Initialize(setup);
}
void NFS_THISCALL Destroy(void* screen) { static_cast<OnlineEALoginScreen*>(screen)->Destroy(); }
void NFS_THISCALL Notify(void* screen, unsigned message, unsigned first, unsigned second, unsigned third) {
    static_cast<OnlineEALoginScreen*>(screen)->HandleMessage(message, first, second, third);
}
void NFS_THISCALL BuildRows(void* screen) { static_cast<OnlineEALoginScreen*>(screen)->BuildChoiceRows(); }
void NFS_THISCALL Reset(void* screen) { static_cast<OnlineEALoginScreen*>(screen)->ResetLobbyMenu(); }
OnlineEALoginScreen* DeleteBorrowed(OnlineEALoginScreen* screen, const volatile unsigned* flags) {
    return screen->Delete(*flags);
}
// Scalar deletion reads the original low flag byte after the complete destructor.
__attribute__((naked, noipa)) OnlineEALoginScreen* NFS_THISCALL Delete(void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 :: "i"(&DeleteBorrowed) : "memory");
}
// Allocation precedes the native factory's read of its physical setup word.
__attribute__((naked, noipa)) OnlineEALoginScreen* Create(void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 :: "i"(&OnlineEALoginScreen::Create) : "memory");
}
} // namespace nfs::frontend::ea_login_entries

#define EA_LOGIN_ENTRY(address, entry) \
    NFS_BIND_CODE(address, nfs::frontend::ea_login_entries::entry); \
    NFS_DIAGNOSTIC_CODE(address, nfs::frontend::ea_login_entries::entry)
EA_LOGIN_ENTRY(0x00553f70, Initialize);
EA_LOGIN_ENTRY(0x00533b40, Destroy);
EA_LOGIN_ENTRY(0x00549a60, Delete);
EA_LOGIN_ENTRY(0x0055bf10, Create);
EA_LOGIN_ENTRY(0x00533fa0, Notify);
EA_LOGIN_ENTRY(0x00533bb0, BuildRows);
EA_LOGIN_ENTRY(0x00549a80, Reset);
#undef EA_LOGIN_ENTRY
