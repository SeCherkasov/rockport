#include "game/frontend/online/challenge_invite_screen.h"
#include "core/original.h"
#include "core/hook.h"
namespace nfs::frontend::challenge_invite_entries {
OnlineChallengeInviteScreen* NFS_THISCALL Initialize(void* screen,void* setup) {return static_cast<OnlineChallengeInviteScreen*>(screen)->Initialize(setup);}
void NFS_THISCALL Destroy(void* screen) {static_cast<OnlineChallengeInviteScreen*>(screen)->Destroy();}
void NFS_THISCALL Notify(void* screen,unsigned message,unsigned first,unsigned second,unsigned third) {static_cast<OnlineChallengeInviteScreen*>(screen)->HandleMessage(message,first,second,third);}
void NFS_THISCALL Refill(void* screen) {static_cast<OnlineChallengeInviteScreen*>(screen)->Refill();}
void NFS_THISCALL PublishSummary(void* screen) {static_cast<OnlineChallengeInviteScreen*>(screen)->PublishSummary();}
void NFS_THISCALL LoadSummary(void* screen) {static_cast<OnlineChallengeInviteScreen*>(screen)->LoadSummary();}
OnlineChallengeInviteScreen* DeleteBorrowed(OnlineChallengeInviteScreen* screen,const volatile unsigned* flags) {return screen->Delete(*flags);}
__attribute__((naked,noipa)) OnlineChallengeInviteScreen* NFS_THISCALL Delete(void*,unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpush %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4" :: "i"(&DeleteBorrowed):"memory");
}
__attribute__((naked,noipa)) OnlineChallengeInviteScreen* Create(void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret" :: "i"(&OnlineChallengeInviteScreen::Create):"memory");
}
} // namespace nfs::frontend::challenge_invite_entries
#define CHALLENGE_ENTRY(address,name) \
    NFS_BIND_CODE(address,nfs::frontend::challenge_invite_entries::name); \
    NFS_DIAGNOSTIC_CODE(address,nfs::frontend::challenge_invite_entries::name)
CHALLENGE_ENTRY(0x005583d0,Initialize);
CHALLENGE_ENTRY(0x00524570,Destroy);
CHALLENGE_ENTRY(0x00541810,Delete);
CHALLENGE_ENTRY(0x005600f0,Create);
CHALLENGE_ENTRY(0x0054d6d0,Notify);
CHALLENGE_ENTRY(0x0054dc90,Refill);
CHALLENGE_ENTRY(0x00541830,PublishSummary);
CHALLENGE_ENTRY(0x005419e0,LoadSummary);
#undef CHALLENGE_ENTRY
