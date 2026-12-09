#include "game/lua/bindings/post_race_presentation.h"
#include "core/hook.h"

namespace nfs::lua {
// The decision reads the original BYTE formal after callbacks can change it.
__attribute__((naked, noipa)) void PostRacePresentation::Show(bool) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&ShowIncoming) : "memory");
}

void PostRacePresentation::ShowWinning() {
    Show(true);
}

void PostRacePresentation::ShowLosing() {
    Show(false);
}
} // namespace nfs::lua
NFS_BIND_CODE(0x0060ac20, nfs::lua::PostRacePresentation::Show);
NFS_DIAGNOSTIC_CODE(0x0060ac20, nfs::lua::PostRacePresentation::Show);
NFS_BIND_CODE(0x00605690, nfs::lua::PostRacePresentation::ShowOnline);
NFS_DIAGNOSTIC_CODE(0x00605690, nfs::lua::PostRacePresentation::ShowOnline);
