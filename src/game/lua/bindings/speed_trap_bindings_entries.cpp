#include "game/lua/bindings/speed_trap_bindings.h"
#include "core/hook.h"

namespace nfs::lua {
#define NFS_SPEED_TRAP_FRONT(Name, Signature, Incoming) \
    __attribute__((naked, noipa)) Signature { \
        asm volatile("pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t" \
            "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tandl $-16,%%esp\n\t" \
            "subl $12,%%esp\n\tleal 8(%%ebp),%%eax\n\tpushl %%eax\n\tcall %P[callee]\n\t" \
            "movl %%ebp,%%esp\n\tpopl %%ebp\n\t.cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret" \
            : : [callee] "i"(&ScriptSpeedTrap::Incoming) : "memory"); \
    }
NFS_SPEED_TRAP_FRONT(IsActive, bool ScriptSpeedTrap::IsActive(void*), IsActiveIncoming)
NFS_SPEED_TRAP_FRONT(Notify, void ScriptSpeedTrap::Notify(void*, void*, void*, float), NotifyIncoming)
#undef NFS_SPEED_TRAP_FRONT
} // namespace nfs::lua

NFS_BIND_CODE(0x00611e80, nfs::lua::ScriptSpeedTrap::IsActive);
NFS_DIAGNOSTIC_CODE(0x00611e80, nfs::lua::ScriptSpeedTrap::IsActive);
NFS_BIND_CODE(0x0060a7b0, nfs::lua::ScriptSpeedTrap::Notify);
NFS_DIAGNOSTIC_CODE(0x0060a7b0, nfs::lua::ScriptSpeedTrap::Notify);
NFS_BIND_CODE(0x005dad50, nfs::lua::ScriptSpeedTrap::StoreCollection);
NFS_DIAGNOSTIC_CODE(0x005dad50, nfs::lua::ScriptSpeedTrap::StoreCollection);
