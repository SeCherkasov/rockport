#include "game/lua/bindings/script_player_context.h"
#include "core/hook.h"

namespace nfs::lua {
void __attribute__((naked, noipa)) ScriptPlayerContext::Navigate(void*, void*, unsigned,
                                                               unsigned char) {
    asm volatile("pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tandl $-16,%%esp\n\t"
        "subl $12,%%esp\n\tleal 8(%%ebp),%%eax\n\tpushl %%eax\n\tcall %P[callee]\n\t"
        "movl %%ebp,%%esp\n\tpopl %%ebp\n\t.cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret"
        : : [callee] "i"(&ScriptPlayerContext::NavigateIncoming) : "memory");
}
} // namespace nfs::lua

NFS_BIND_CODE(0x00605360, nfs::lua::ScriptPlayerContext::Navigate);
NFS_DIAGNOSTIC_CODE(0x00605360, nfs::lua::ScriptPlayerContext::Navigate);
NFS_BIND_CODE(0x00612370, nfs::lua::ScriptPlayerContext::Element);
NFS_DIAGNOSTIC_CODE(0x00612370, nfs::lua::ScriptPlayerContext::Element);

NFS_BIND_CODE(0x0060a760, nfs::lua::ScriptPlayerContext::IsLocalElement);
NFS_DIAGNOSTIC_CODE(0x0060a760, nfs::lua::ScriptPlayerContext::IsLocalElement);
