#include "game/frontend/scripts/fescript.h"
#include "core/hook.h"

namespace nfs::frontend {
namespace {
void NameIncoming(FEScript* script, const char* volatile* name) {
    script->SetNameBorrowed(*name);
}
}  // namespace

// The public entry retains the original name home across ReleaseName.
__attribute__((naked, noipa))
void NFS_THISCALL FEScript::SetName(FEScript*, const char*) {
    asm volatile("lea 4(%%esp),%%eax\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
                 "ret $4" :: "i"(&NameIncoming) : "memory");
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x005b2810, nfs::frontend::FEScript::SetName);
NFS_DIAGNOSTIC_CODE(0x005b2810, nfs::frontend::FEScript::SetName);
NFS_BIND_CODE(0x005b2880, nfs::frontend::FEScript::SetRepeatMode);
NFS_DIAGNOSTIC_CODE(0x005b2880, nfs::frontend::FEScript::SetRepeatMode);
NFS_BIND_CODE(0x005b28c0, nfs::frontend::FEScript::SetTrackDuration);
NFS_DIAGNOSTIC_CODE(0x005b28c0, nfs::frontend::FEScript::SetTrackDuration);
NFS_BIND_CODE(0x005b2910, nfs::frontend::FEScript::FindTrackByOutput);
NFS_DIAGNOSTIC_CODE(0x005b2910, nfs::frontend::FEScript::FindTrackByOutput);
