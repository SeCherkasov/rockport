#include "game/frontend/scripts/fekeytrack.h"
#include "game/frontend/scripts/fescript.h"
#include "core/hook.h"

namespace nfs::frontend {
namespace {
void InsertIncoming(FEKeyTrack* track, void* volatile* node) {
    track->InsertKeyBorrowed(*node);
}
void RescaleIncoming(FEScript* script, volatile int* duration) {
    script->RescaleKeyTimesBorrowed(*duration);
}
}  // namespace

// The node word is read after ResolveHead; its caller-visible home stays live.
__attribute__((naked, noipa))
void NFS_THISCALL FEKeyTrack::InsertKey(FEKeyTrack*, void*) {
    asm volatile("lea 4(%%esp),%%eax\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
                 "ret $4" :: "i"(&InsertIncoming) : "memory");
}

// Keep the original duration cell for the initial FILD and late publication.
__attribute__((naked, noipa))
void NFS_THISCALL FEScript::RescaleKeyTimes(FEScript*, int) {
    asm volatile("lea 4(%%esp),%%eax\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
                 "ret $4" :: "i"(&RescaleIncoming) : "memory");
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x005b58c0, nfs::frontend::FEKeyTrack::StorageSize);
NFS_DIAGNOSTIC_CODE(0x005b58c0, nfs::frontend::FEKeyTrack::StorageSize);
NFS_BIND_CODE(0x005b5900, nfs::frontend::FEKeyTrack::InsertKey);
NFS_DIAGNOSTIC_CODE(0x005b5900, nfs::frontend::FEKeyTrack::InsertKey);
NFS_BIND_CODE(0x005b2990, nfs::frontend::FEScript::RescaleKeyTimes);
NFS_DIAGNOSTIC_CODE(0x005b2990, nfs::frontend::FEScript::RescaleKeyTimes);
