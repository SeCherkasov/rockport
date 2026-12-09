#include "game/lua/bindings/script_vehicle_commands.h"
#include "core/hook.h"

namespace nfs::lua {
__attribute__((naked, noipa)) void ScriptVehicleCommands::JackKnife(void*) {
    // Keep the native first word available as the later channel scratch pointer.
    asm volatile("pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tandl $-16,%%esp\n\t"
        "subl $12,%%esp\n\tleal 8(%%ebp),%%eax\n\tpushl %%eax\n\tcall %P[callee]\n\t"
        "movl %%ebp,%%esp\n\tpopl %%ebp\n\t.cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret"
        : : [callee] "i"(&ScriptVehicleCommands::JackKnifeIncoming)
        : "memory");
}

__attribute__((naked, noipa)) void ScriptVehicleCommands::SetTrafficSpeed(
    void*, unsigned, unsigned) {
    // Preserve the three physical incoming words across the vehicle query.
    asm volatile("pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tandl $-16,%%esp\n\t"
        "subl $12,%%esp\n\tleal 8(%%ebp),%%eax\n\tpushl %%eax\n\tcall %P[callee]\n\t"
        "movl %%ebp,%%esp\n\tpopl %%ebp\n\t.cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret"
        : : [callee] "i"(&ScriptVehicleCommands::SetTrafficSpeedIncoming)
        : "memory");
}
} // namespace nfs::lua

NFS_BIND_CODE(0x00605030, nfs::lua::ScriptVehicleCommands::JackKnife);
NFS_DIAGNOSTIC_CODE(0x00605030, nfs::lua::ScriptVehicleCommands::JackKnife);
NFS_BIND_CODE(0x00605090, nfs::lua::ScriptVehicleCommands::SetTrafficSpeed);
NFS_DIAGNOSTIC_CODE(0x00605090, nfs::lua::ScriptVehicleCommands::SetTrafficSpeed);
