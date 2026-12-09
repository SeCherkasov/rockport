#include "game/lua/bindings/script_race_startup.h"
#include "core/hook.h"

namespace nfs::lua {
// The public context word becomes allocation and F32 floor scratch later.
void __attribute__((naked, noipa)) ScriptRaceStartup::Start(void*) {
    asm volatile("pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tandl $-16,%%esp\n\t"
        "subl $12,%%esp\n\tleal 8(%%ebp),%%eax\n\tpushl %%eax\n\t"
        "call %P[body]\n\tmovl %%ebp,%%esp\n\tpopl %%ebp\n\t"
        ".cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret"
        : : [body] "i"(&ScriptRaceStartup::StartIncoming) : "memory");
}
} // namespace nfs::lua

NFS_BIND_CODE(0x0060dbd0, nfs::lua::ScriptRaceStartup::Start);
NFS_DIAGNOSTIC_CODE(0x0060dbd0, nfs::lua::ScriptRaceStartup::Start);
NFS_BIND_CODE(0x00604ed0, nfs::lua::ScriptRaceStartup::SetActivity);
NFS_DIAGNOSTIC_CODE(0x00604ed0, nfs::lua::ScriptRaceStartup::SetActivity);
