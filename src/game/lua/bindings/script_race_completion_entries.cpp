#include "game/lua/bindings/script_race_completion.h"
#include "core/hook.h"

namespace nfs::lua {
void __attribute__((naked, noipa)) ScriptRaceCompletion::NotifyFinished(void*) {
    asm volatile("pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tandl $-16,%%esp\n\t"
        "subl $12,%%esp\n\tleal 8(%%ebp),%%eax\n\tpushl %%eax\n\tcall %P[body]\n\t"
        "movl %%ebp,%%esp\n\tpopl %%ebp\n\t.cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret"
        : : [body] "i"(&ScriptRaceCompletion::NotifyFinishedIncoming) : "memory");
}
} // namespace nfs::lua
NFS_BIND_CODE(0x006119f0, nfs::lua::ScriptRaceCompletion::NotifyFinished);
NFS_DIAGNOSTIC_CODE(0x006119f0, nfs::lua::ScriptRaceCompletion::NotifyFinished);
