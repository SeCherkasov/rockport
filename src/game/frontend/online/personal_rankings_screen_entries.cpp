#include "game/frontend/online/personal_rankings_screen.h"
#include "core/original.h"
#include "core/hook.h"
namespace nfs::frontend::personal_rankings_entries {
OnlinePersonalRankingsScreen* NFS_THISCALL Initialize(void* screen, void* setup) {
    return static_cast<OnlinePersonalRankingsScreen*>(screen)->Initialize(setup);
}
void NotifyBorrowed(OnlinePersonalRankingsScreen* screen, volatile unsigned* words) {
    screen->HandleMessage(words);
}
__attribute__((naked, noipa)) void NFS_THISCALL Notify(void*, unsigned, unsigned, unsigned, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpush %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $16" :: "i"(&NotifyBorrowed) : "memory");
}
OnlinePersonalRankingsScreen* DeleteBorrowed(OnlinePersonalRankingsScreen* screen, const volatile unsigned* flags) {
    return screen->Delete(*flags);
}
__attribute__((naked, noipa)) OnlinePersonalRankingsScreen* NFS_THISCALL Delete(void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpush %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4" :: "i"(&DeleteBorrowed) : "memory");
}
__attribute__((naked, noipa)) OnlinePersonalRankingsScreen* Create(void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret" :: "i"(&OnlinePersonalRankingsScreen::Create) : "memory");
}
} // namespace nfs::frontend::personal_rankings_entries
#define RANKINGS_ENTRY(address, name) \
    NFS_BIND_CODE(address, nfs::frontend::personal_rankings_entries::name); \
    NFS_DIAGNOSTIC_CODE(address, nfs::frontend::personal_rankings_entries::name)
RANKINGS_ENTRY(0x00556dd0, Initialize);
RANKINGS_ENTRY(0x00556ee0, Delete);
RANKINGS_ENTRY(0x00556f00, Notify);
RANKINGS_ENTRY(0x0055eae0, Create);
#undef RANKINGS_ENTRY
