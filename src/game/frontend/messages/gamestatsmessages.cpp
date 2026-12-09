#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/screen_stack.h"
#include "core/original.h"
#include "core/hook.h"
#include "game/frontend/screens/main_menu_screen.h"

extern "C" const char* MainMenuDispatch(nfs::frontend::MainMenuScreen*, const volatile unsigned*)
    __asm__("nfs_main_menu_dispatch");

namespace nfs::frontend {
// Only this boundary retains 55A06F..55A249's physical tail-open argument cells.
__attribute__((naked)) void NFS_THISCALL HandleGameStatsMessage_559fc0(
    void*, unsigned, unsigned, unsigned, unsigned) {
    asm volatile(
        "pushl %ebp\n\t"
        "movl %esp, %ebp\n\t"
        "andl $-16, %esp\n\t"
        "subl $16, %esp\n\t"
        "movl %ecx, (%esp)\n\t"
        "leal 8(%ebp), %eax\n\t"
        "movl %eax, 4(%esp)\n\t"
        "call nfs_main_menu_dispatch\n\t"
        "movl %ebp, %esp\n\t"
        "popl %ebp\n\t"
        "testl %eax, %eax\n\t"
        "jnz 1f\n\t"
        "ret $16\n\t"
        "1: movl $0, 16(%esp)\n\t"
        "movl $0, 12(%esp)\n\t"
        "movl $0, 8(%esp)\n\t"
        "movl %eax, 4(%esp)\n\t"
        "movl " NFS_ASM_AT(publishedFrontendController, +0x0, 0x0091cadc) ", %ecx\n\t"  // 0x91CADC
        "jmp " "nfs_screen_stack_switch" "\n\t");  // 0x525940
}
}
NFS_BIND_CODE(0x00559fc0, nfs::frontend::HandleGameStatsMessage_559fc0);
NFS_DIAGNOSTIC_CODE(0x00559fc0, nfs::frontend::HandleGameStatsMessage_559fc0);
