#include "game/frontend/scripts/script_events.h"
#include "game/frontend/packages/fepackage.h"
#include "core/hook.h"

namespace nfs::frontend {
namespace {
void ResizeIncoming(FEEventArray* events, volatile unsigned* count) {
    events->ResizeBorrowed(*count);
}
void EventsIncoming(FEPackage* package, ScriptEventPacket* packet) {
    package->IssueScriptEventsBorrowed(*packet);
}
}  // namespace

// Allocation replaces the original argument word; retain its physical address.
__attribute__((naked, noipa))
void NFS_THISCALL FEEventArray::Resize(FEEventArray*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
                 "ret $4" :: "i"(&ResizeIncoming) : "memory");
}

// The range walker writes and later reloads its actual third/fifth words.
__attribute__((naked, noipa))
void NFS_THISCALL FEPackage::IssueScriptEvents(
    FEPackage*, FEngine*, FEObject*, FEScript*, unsigned, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
                 "ret $20" :: "i"(&EventsIncoming) : "memory");
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x005b5350, nfs::frontend::FEEventArray::Resize);
NFS_DIAGNOSTIC_CODE(0x005b5350, nfs::frontend::FEEventArray::Resize);
NFS_BIND_CODE(0x005ad5f0, nfs::frontend::FEEventArray::Release);
NFS_DIAGNOSTIC_CODE(0x005ad5f0, nfs::frontend::FEEventArray::Release);
NFS_BIND_CODE(0x005bc530, nfs::frontend::FEPackage::IssueScriptEvents);
NFS_DIAGNOSTIC_CODE(0x005bc530, nfs::frontend::FEPackage::IssueScriptEvents);
