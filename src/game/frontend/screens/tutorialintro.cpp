#include "game/frontend/screens/feanytutorialscreen.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::frontend {
namespace {
__attribute__((noinline)) void* NFS_THISCALL InitializeTutorial(
    void* screen, volatile unsigned& setupCell) {
    return static_cast<FEAnyTutorialScreen*>(screen)->Initialize(setupCell);
}
}
// Borrow original S+4: inline state and the tail EH action share this cell.
__attribute__((naked)) void* NFS_THISCALL FEAnyTutorialScreen_FEAnyTutorialScreen(void*, void*) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\tcall %c0\n\tret $4\n\t"
                 : : "i"(&InitializeTutorial) : "memory");
}
}  // namespace nfs::frontend
NFS_BIND_CODE(0x0054ef70, nfs::frontend::FEAnyTutorialScreen_FEAnyTutorialScreen);
NFS_DIAGNOSTIC_CODE(0x0054ef70, nfs::frontend::FEAnyTutorialScreen_FEAnyTutorialScreen);
