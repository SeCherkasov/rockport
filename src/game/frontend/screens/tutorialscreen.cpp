#include "game/frontend/screens/ingameanytutorialscreen.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::frontend {
namespace {
__attribute__((noinline)) void* NFS_THISCALL InitializeTutorial(
    void* screen, volatile unsigned& setupCell) {
    return static_cast<InGameAnyTutorialScreen*>(screen)->Initialize(setupCell);
}
}
// Borrow original S+4: inline state and the tail EH action share this cell.
__attribute__((naked)) void* NFS_THISCALL InGameAnyTutorialScreen_InGameAnyTutorialScreen(void*, void*) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\tcall %c0\n\tret $4\n\t"
                 : : "i"(&InitializeTutorial) : "memory");
}
}  // namespace nfs::frontend
NFS_BIND_CODE(0x0058f320, nfs::frontend::InGameAnyTutorialScreen_InGameAnyTutorialScreen);
NFS_DIAGNOSTIC_CODE(0x0058f320, nfs::frontend::InGameAnyTutorialScreen_InGameAnyTutorialScreen);
