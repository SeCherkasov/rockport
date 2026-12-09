#include "game/frontend/engine/fengine.h"

#include "core/hook.h"
#include "core/original.h"

namespace nfs::frontend {
namespace {
void DispatchIncoming(FEngine* engine, FEPackage* const volatile* package) {
    engine->DispatchPackagePadEventsBorrowed(*package);
}
}  // namespace

// Native 0x005C20A0 repeatedly reloads its actual S+4 after callbacks.
// Both the typed caller and raw registration enter this same borrowed front.
__attribute__((naked, noipa))
void NFS_THISCALL FEngine::DispatchPackagePadEvents(FEngine*, FEPackage*) {
    asm volatile("lea 4(%%esp),%%eax\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 :: "i"(&DispatchIncoming) : "memory");
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x005c20a0, nfs::frontend::FEngine::DispatchPackagePadEvents);
NFS_DIAGNOSTIC_CODE(0x005c20a0, nfs::frontend::FEngine::DispatchPackagePadEvents);
