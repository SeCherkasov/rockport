#include "game/frontend/screens/online_player_options_screen.h"
#include "core/hook.h"

namespace nfs::frontend {
void NFS_THISCALL OnlinePlayerOptionsScreen::DispatchEvent(
    OnlinePlayerOptionsScreen*, unsigned, void*, void*, void*) {
    asm volatile(
        "pushl 4(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\taddl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $16"
        : : "i"(&OnlinePlayerOptionsScreen::DispatchEventBody));
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x0055f7d0, nfs::frontend::OnlinePlayerOptionsScreen::DispatchEvent);
NFS_DIAGNOSTIC_CODE(0x0055f7d0, nfs::frontend::OnlinePlayerOptionsScreen::DispatchEvent);
