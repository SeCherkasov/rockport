#include "game/lua/bindings/script_hud_messages.h"
#include "core/hook.h"

namespace nfs::lua {
// Preserve the original word across allocation; stages remain ordinary C++.
void __attribute__((naked, noipa)) ScriptHudMessages::ShowTimeExtension(unsigned) {
    asm volatile("pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tandl $-16,%%esp\n\t"
        "subl $12,%%esp\n\tleal 8(%%ebp),%%eax\n\tpushl %%eax\n\tcall %P[callee]\n\t"
        "movl %%ebp,%%esp\n\tpopl %%ebp\n\t.cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret"
        : : [callee] "i"(&ScriptHudMessages::ShowTimeExtensionIncoming) : "memory");
}
} // namespace nfs::lua

NFS_BIND_CODE(0x006113e0, nfs::lua::ScriptHudMessages::ShowTimeExtension);
NFS_DIAGNOSTIC_CODE(0x006113e0, nfs::lua::ScriptHudMessages::ShowTimeExtension);
NFS_BIND_CODE(0x006121c0, nfs::lua::ScriptHudMessages::ShowScreenMessage);
NFS_DIAGNOSTIC_CODE(0x006121c0, nfs::lua::ScriptHudMessages::ShowScreenMessage);

NFS_BIND_CODE(0x00611320, nfs::lua::ScriptHudMessages::ShowLocalizedMessage);
NFS_DIAGNOSTIC_CODE(0x00611320, nfs::lua::ScriptHudMessages::ShowLocalizedMessage);

NFS_BIND_CODE(0x00605340, nfs::lua::ScriptHudMessages::ShowGPS);
NFS_DIAGNOSTIC_CODE(0x00605340, nfs::lua::ScriptHudMessages::ShowGPS);
