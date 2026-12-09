#include "game/frontend/screens/online_player_options_screen.h"
#include "core/hook.h"

namespace nfs::frontend {
unsigned NFS_THISCALL OnlinePlayerOptionsScreen::SendInvitation(
    OnlinePlayerOptionsScreen*, void*) {
    asm volatile(
        "leal 4(%%esp), %%eax\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\t"
        "addl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "ret $4" : : "i"(&OnlinePlayerOptionsScreen::SendInvitationBody));
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x0054c570, nfs::frontend::OnlinePlayerOptionsScreen::SendInvitation);
NFS_DIAGNOSTIC_CODE(0x0054c570, nfs::frontend::OnlinePlayerOptionsScreen::SendInvitation);
NFS_BIND_CODE(0x0054c7e0, nfs::frontend::OnlinePlayerOptionsScreen::SendPrivateMessage);
NFS_DIAGNOSTIC_CODE(0x0054c7e0, nfs::frontend::OnlinePlayerOptionsScreen::SendPrivateMessage);
