#include "game/audio/players/aems_bank_player.h"
#include "core/hook.h"
namespace nfs::audio {
__attribute__((naked,noipa)) int Apply_81a330(void*,void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
      "call %P[body]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
      : : [body] "i"(&AemsBankPlayer::ApplyEvent) : "memory");
}
__attribute__((naked,noipa)) void ApplyEntryLevels_81a3bc(unsigned char*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
      "call %P[body]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
      : : [body] "i"(&AemsBankPlayer::ApplyEntryLevels) : "memory");
}
__attribute__((naked,noipa)) int RefreshPlayer_81a451(unsigned char*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
      "call %P[body]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
      : : [body] "i"(&AemsBankPlayer::RefreshBank) : "memory");
}
int Update_81a52c(void* player) {
    return static_cast<AemsBankPlayer*>(player)->AdvancePlayback();
}
}
namespace nfs::video {
// Retain the established symbol used by the legacy callback table.
int ClearSelectedEntry_81a42f(void* player) {
    return static_cast<nfs::audio::AemsBankPlayer*>(player)->ResetPlayback();
}
}
NFS_BIND_CODE(0x0081a330,nfs::audio::Apply_81a330);
NFS_DIAGNOSTIC_CODE(0x0081a330,nfs::audio::Apply_81a330);
NFS_BIND_CODE(0x0081a3bc,nfs::audio::ApplyEntryLevels_81a3bc);
NFS_DIAGNOSTIC_CODE(0x0081a3bc,nfs::audio::ApplyEntryLevels_81a3bc);
NFS_BIND_CODE(0x0081a42f,nfs::video::ClearSelectedEntry_81a42f);
NFS_DIAGNOSTIC_CODE(0x0081a42f,nfs::video::ClearSelectedEntry_81a42f);
NFS_BIND_CODE(0x0081a451,nfs::audio::RefreshPlayer_81a451);
NFS_DIAGNOSTIC_CODE(0x0081a451,nfs::audio::RefreshPlayer_81a451);
NFS_BIND_CODE(0x0081a52c,nfs::audio::Update_81a52c);
NFS_DIAGNOSTIC_CODE(0x0081a52c,nfs::audio::Update_81a52c);
