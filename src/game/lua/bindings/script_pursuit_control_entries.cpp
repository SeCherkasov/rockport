#include "game/lua/bindings/script_pursuit_control.h"
#include "core/hook.h"

namespace nfs::lua {
// Only the input cell is transported. Hashing, lookups, message construction
// and delivery remain ordinary C++ stages, with reads at the native boundary.
#define NFS_PURSUIT_INCOMING(method, params, body, cellOffset) \
void __attribute__((naked, noipa)) ScriptPursuitControl::method params { \
    asm volatile("pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t" \
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tandl $-16,%%esp\n\t" \
        "subl $12,%%esp\n\tleal %c[offset](%%ebp),%%eax\n\tpushl %%eax\n\tcall %P[callee]\n\t" \
        "movl %%ebp,%%esp\n\tpopl %%ebp\n\t.cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret" \
        : : [callee] "i"(&ScriptPursuitControl::body), [offset] "i"(cellOffset) : "memory"); \
}
NFS_PURSUIT_INCOMING(SetCopsEnabled, (unsigned), SetCopsEnabledIncoming, 8)
NFS_PURSUIT_INCOMING(ForceStart, (int), ForceStartIncoming, 8)
NFS_PURSUIT_INCOMING(EnterGate, (void*, const char*), EnterGateIncoming, 12)
NFS_PURSUIT_INCOMING(SetHeat, (float), SetHeatIncoming, 8)
#undef NFS_PURSUIT_INCOMING
} // namespace nfs::lua

NFS_BIND_CODE(0x00604f40, nfs::lua::ScriptPursuitControl::SetCopsEnabled);
NFS_DIAGNOSTIC_CODE(0x00604f40, nfs::lua::ScriptPursuitControl::SetCopsEnabled);
NFS_BIND_CODE(0x0060aac0, nfs::lua::ScriptPursuitControl::ForceStart);
NFS_DIAGNOSTIC_CODE(0x0060aac0, nfs::lua::ScriptPursuitControl::ForceStart);
NFS_BIND_CODE(0x00611fb0, nfs::lua::ScriptPursuitControl::EnterGate);
NFS_DIAGNOSTIC_CODE(0x00611fb0, nfs::lua::ScriptPursuitControl::EnterGate);
NFS_BIND_CODE(0x00611ff0, nfs::lua::ScriptPursuitControl::ExitGate);
NFS_DIAGNOSTIC_CODE(0x00611ff0, nfs::lua::ScriptPursuitControl::ExitGate);
NFS_BIND_CODE(0x00612660, nfs::lua::ScriptPursuitControl::SetHeat);
NFS_DIAGNOSTIC_CODE(0x00612660, nfs::lua::ScriptPursuitControl::SetHeat);

NFS_BIND_CODE(0x0060aab0, nfs::lua::ScriptPursuitControl::NoNewPursuitsOrCops);
NFS_DIAGNOSTIC_CODE(0x0060aab0, nfs::lua::ScriptPursuitControl::NoNewPursuitsOrCops);

NFS_BIND_CODE(0x0060ab10, nfs::lua::ScriptPursuitControl::ResetCopsForRestart);
NFS_DIAGNOSTIC_CODE(0x0060ab10, nfs::lua::ScriptPursuitControl::ResetCopsForRestart);

NFS_BIND_CODE(0x0060ae00, nfs::lua::ScriptPursuitControl::PreventPlayerBeingBusted);
NFS_DIAGNOSTIC_CODE(0x0060ae00, nfs::lua::ScriptPursuitControl::PreventPlayerBeingBusted);
