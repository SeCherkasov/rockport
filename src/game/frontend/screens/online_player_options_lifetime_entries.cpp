#include "game/frontend/screens/online_player_options_screen.h"
#include "core/hook.h"

namespace nfs::frontend {
void* NFS_THISCALL OnlinePlayerOptionsScreen::InitializeStorage(void*, void*) {
    // Copy the original S4 once; callbacks never receive that incoming home.
    asm volatile(
        "pushl 4(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\t"
        "addl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : "i"(&OnlinePlayerOptionsScreen::InitializeBody));
}
void NFS_THISCALL OnlinePlayerOptionsScreen::DestroyStorage(void* storage) {
    static_cast<OnlinePlayerOptionsScreen*>(storage)->Destroy();
}

// Borrow only original S4; private helper frames are not native-frame mirrors.
OnlinePlayerOptionsScreen* OnlinePlayerOptionsScreen::Create(void*) {
    asm volatile(
        "lea 4(%%esp),%%eax\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\t"
        "add $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : "i"(&OnlinePlayerOptionsScreen::CreateBody) : "memory");
}

OnlinePlayerOptionsScreen* NFS_THISCALL OnlinePlayerOptionsScreen::Delete(
    OnlinePlayerOptionsScreen*, unsigned) {
    asm volatile(
        "lea 4(%%esp),%%edx\n\t"
        "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : "i"(&OnlinePlayerOptionsScreen::DeleteBody) : "memory");
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x0055f6e0, nfs::frontend::OnlinePlayerOptionsScreen::InitializeStorage);
NFS_DIAGNOSTIC_CODE(0x0055f6e0, nfs::frontend::OnlinePlayerOptionsScreen::InitializeStorage);
NFS_BIND_CODE(0x0054c080, nfs::frontend::OnlinePlayerOptionsScreen::DestroyStorage);
NFS_DIAGNOSTIC_CODE(0x0054c080, nfs::frontend::OnlinePlayerOptionsScreen::DestroyStorage);

NFS_BIND_CODE(0x00562300, nfs::frontend::OnlinePlayerOptionsScreen::Create);
NFS_DIAGNOSTIC_CODE(0x00562300, nfs::frontend::OnlinePlayerOptionsScreen::Create);
NFS_BIND_CODE(0x005577b0, nfs::frontend::OnlinePlayerOptionsScreen::Delete);
NFS_DIAGNOSTIC_CODE(0x005577b0, nfs::frontend::OnlinePlayerOptionsScreen::Delete);
