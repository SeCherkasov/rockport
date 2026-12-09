#include "game/frontend/race/challenge_series_screen.h"
#include "core/original.h"
#include "core/hook.h"

namespace nfs::frontend::challenge_series_entries {
ChallengeSeriesScreen* InitializeBorrowed(ChallengeSeriesScreen* screen,volatile unsigned* word) { return screen->Initialize(*word); }
ChallengeSeriesScreen* DeleteBorrowed(ChallengeSeriesScreen* screen,const volatile unsigned* word) { return screen->Delete(*word); }
void AddRaceBorrowed(ChallengeSeriesScreen* screen,volatile unsigned* word) { screen->AddRace(*word); }
void NotifyBorrowed(ChallengeSeriesScreen* screen,volatile unsigned* words) { screen->HandleMessage(words); }
// These fronts expose true incoming storage, not a synthetic private packet.
__attribute__((naked,noipa)) ChallengeSeriesScreen* NFS_THISCALL Initialize(void*,void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 :: "i"(&InitializeBorrowed) : "memory");
}
__attribute__((naked,noipa)) ChallengeSeriesScreen* NFS_THISCALL Delete(void*,unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 :: "i"(&DeleteBorrowed) : "memory");
}
__attribute__((naked,noipa)) void NFS_THISCALL AddRace(void*,void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 :: "i"(&AddRaceBorrowed) : "memory");
}
__attribute__((naked,noipa)) void NFS_THISCALL Notify(void*,unsigned,unsigned,unsigned,unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $16"
                 :: "i"(&NotifyBorrowed) : "memory");
}
__attribute__((naked,noipa)) ChallengeSeriesScreen* Create(void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 :: "i"(&ChallengeSeriesScreen::Create) : "memory");
}
__attribute__((naked,noipa)) ChallengeSeriesScreen* NFS_THISCALL DeleteFromScroller(void*,unsigned) {
    asm volatile("sub $0x2c,%%ecx\n\tjmp %P0" :: "i"(&Delete) : "memory");
}
__attribute__((naked,noipa)) void NFS_THISCALL NotifyFromScroller(void*,unsigned,unsigned,unsigned,unsigned) {
    asm volatile("sub $0x2c,%%ecx\n\tjmp %P0" :: "i"(&Notify) : "memory");
}
unsigned NFS_THISCALL Destroy(void* screen) { return static_cast<ChallengeSeriesScreen*>(screen)->Destroy(); }
void NFS_THISCALL AskDialog(void* screen) { static_cast<ChallengeSeriesScreen*>(screen)->AskRestartDialog(); }
void NFS_THISCALL FillRaces(void* screen) { static_cast<ChallengeSeriesScreen*>(screen)->FillRaces(); }
void NFS_THISCALL RefreshHeader(void* scroller) {
    reinterpret_cast<ChallengeSeriesScreen*>(static_cast<unsigned char*>(scroller)-0x2c)->RefreshHeader();
}
} // namespace nfs::frontend::challenge_series_entries
#define CHALLENGE_ENTRY(address,name) \
    NFS_BIND_CODE(address,nfs::frontend::challenge_series_entries::name); \
    NFS_DIAGNOSTIC_CODE(address,nfs::frontend::challenge_series_entries::name)
CHALLENGE_ENTRY(0x007b5630,Initialize);
CHALLENGE_ENTRY(0x007b5760,Destroy);
CHALLENGE_ENTRY(0x007a4140,AskDialog);
CHALLENGE_ENTRY(0x007a4190,RefreshHeader);
CHALLENGE_ENTRY(0x007ae680,Notify);
CHALLENGE_ENTRY(0x007ae8a0,AddRace);
CHALLENGE_ENTRY(0x007ae950,FillRaces);
CHALLENGE_ENTRY(0x007bab20,Delete);
CHALLENGE_ENTRY(0x00570cc0,Create);
CHALLENGE_ENTRY(0x007b5740,DeleteFromScroller);
CHALLENGE_ENTRY(0x007b5750,NotifyFromScroller);
#undef CHALLENGE_ENTRY
