#include "game/frontend/screens/online_player_options_screen.h"
#include "core/hook.h"

namespace nfs::frontend {
unsigned NFS_THISCALL OnlinePlayerOptionsScreen::AdvancePending(
    OnlinePlayerOptionsScreen*) {
    asm volatile(
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\t"
        "addl $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
        "ret" : : "i"(&OnlinePlayerOptionsScreen::AdvancePendingBody));
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x005579e0, nfs::frontend::OnlinePlayerOptionsScreen::AdvancePending);
NFS_DIAGNOSTIC_CODE(0x005579e0, nfs::frontend::OnlinePlayerOptionsScreen::AdvancePending);
NFS_BIND_CODE(0x005142b0, nfs::frontend::OnlinePlayerOptionsScreen::ShowMessageAction);
NFS_DIAGNOSTIC_CODE(0x005142b0, nfs::frontend::OnlinePlayerOptionsScreen::ShowMessageAction);
