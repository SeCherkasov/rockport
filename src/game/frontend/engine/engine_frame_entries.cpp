#include "game/frontend/engine/fengine.h"

#include "core/hook.h"
#include "core/original.h"

namespace nfs::frontend {
namespace {
void AdvanceIncoming(FEngine* engine, const volatile int* elapsed) {
    engine->AdvanceFrameBorrowed(*elapsed);
}
}  // namespace

// Native 0x005C53C0 reloads its actual first word after sampling and callbacks.
// Its second word is unused but both original words are removed by RET8.
__attribute__((naked, noipa))
void NFS_THISCALL FEngine::AdvanceFrame(FEngine*, int, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8"
                 :: "i"(&AdvanceIncoming) : "memory");
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x005c53c0, nfs::frontend::FEngine::AdvanceFrame);
NFS_DIAGNOSTIC_CODE(0x005c53c0, nfs::frontend::FEngine::AdvanceFrame);
