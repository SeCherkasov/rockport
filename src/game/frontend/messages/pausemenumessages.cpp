#include "core/original.h"
#include "core/hook.h"
#include "game/frontend/screens/pause_menu_screen.h"

extern "C" void PauseMenuDispatch(nfs::frontend::PauseMenuScreen*, volatile unsigned*)
    __asm__("nfs_pause_menu_dispatch");

namespace nfs::frontend {
// Retain the original argument cells: S+0xc is also the native allocation cell.
__attribute__((naked)) void NFS_THISCALL HandlePauseMenuMessage_54ff10(
    void*, unsigned, unsigned, unsigned, unsigned) {
    asm volatile(
        "pushl %ebp\n\t"
        "movl %esp, %ebp\n\t"
        "andl $-16, %esp\n\t"
        "subl $16, %esp\n\t"
        "movl %ecx, (%esp)\n\t"
        "leal 8(%ebp), %eax\n\t"
        "movl %eax, 4(%esp)\n\t"
        "call nfs_pause_menu_dispatch\n\t"
        "movl %ebp, %esp\n\t"
        "popl %ebp\n\t"
        "ret $16\n\t");
}
}
NFS_BIND_CODE(0x0054ff10, nfs::frontend::HandlePauseMenuMessage_54ff10);
NFS_DIAGNOSTIC_CODE(0x0054ff10, nfs::frontend::HandlePauseMenuMessage_54ff10);
