#include "game/camera/actions/cd_action_ice.h"
#include "core/hook.h"

namespace nfs::camera {
// Table894C84 supplies owner+18. Rebind tail consumes the original S4.
__attribute__((naked,noipa)) void NFS_THISCALL DropBindingsForKey_473f50(
    [[maybe_unused]] void* face, [[maybe_unused]] void* candidate) {
    asm volatile("pushl 4(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\tsubl $0x18,%%ecx\n\t"
        "call %c[body]\n\t.cfi_adjust_cfa_offset -4\n\ttestl %%eax,%%eax\n\tjz 1f\n\t"
        "movl %%eax,%%ecx\n\tmovl $0,4(%%esp)\n\tjmp " NFS_ASM_CODE(7891392) "\n\t1:\n\tret $4"
        : : [body] "i"(&IceDropBindings));
}
}
NFS_BIND_CODE(0x00473f50, nfs::camera::DropBindingsForKey_473f50);
NFS_DIAGNOSTIC_CODE(0x00473f50, nfs::camera::DropBindingsForKey_473f50);
