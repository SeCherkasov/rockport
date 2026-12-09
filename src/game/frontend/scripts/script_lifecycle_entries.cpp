#include "game/frontend/scripts/script_lifetime_internal.h"

#include "core/hook.h"

namespace nfs::frontend {
namespace {
void SetTrackCountIncoming(FEScript* script, volatile unsigned* count) {
    script->SetTrackCountBorrowed(*count);
}
FEScript* CopyScriptIncoming(FEScript* script, ScriptCopyPacket* packet) {
    return script->CopyConstructBorrowed(*packet);
}
}

// Count is late after old-array callbacks, then becomes the allocation credit.
__attribute__((naked, noipa))
void NFS_THISCALL FEScript::SetTrackCount(FEScript*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 :: "i"(&SetTrackCountIncoming) : "memory");
}

// Source is held after initial publications; both words remain native scratch.
__attribute__((naked, noipa))
FEScript* NFS_THISCALL FEScript::CopyConstruct(FEScript*, FEScript*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8"
                 :: "i"(&CopyScriptIncoming) : "memory");
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x005b3d60, nfs::frontend::FEScript::Initialize);
NFS_DIAGNOSTIC_CODE(0x005b3d60, nfs::frontend::FEScript::Initialize);
NFS_BIND_CODE(0x005bf190, nfs::frontend::FEScript::Destroy);
NFS_DIAGNOSTIC_CODE(0x005bf190, nfs::frontend::FEScript::Destroy);
NFS_BIND_CODE(0x005bf230, nfs::frontend::FEScript::SetTrackCount);
NFS_DIAGNOSTIC_CODE(0x005bf230, nfs::frontend::FEScript::SetTrackCount);
NFS_BIND_CODE(0x005c2dc0, nfs::frontend::FEScript::CopyConstruct);
NFS_DIAGNOSTIC_CODE(0x005c2dc0, nfs::frontend::FEScript::CopyConstruct);
NFS_BIND_CODE(0x005c2fc0, nfs::frontend::FEScript::Assign);
NFS_DIAGNOSTIC_CODE(0x005c2fc0, nfs::frontend::FEScript::Assign);
