#include "game/lua/bindings/script_vehicle_operations.h"
#include "core/hook.h"

namespace nfs::lua {
void __attribute__((naked, noipa)) ScriptVehicleOperations::SabotageEngine(void*, unsigned) {
    asm volatile("pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tandl $-16,%%esp\n\t"
        "subl $12,%%esp\n\tleal 8(%%ebp),%%eax\n\tpushl %%eax\n\tcall %P[callee]\n\t"
        "movl %%ebp,%%esp\n\tpopl %%ebp\n\t.cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret"
        : : [callee] "i"(&ScriptVehicleOperations::SabotageEngineIncoming) : "memory");
}
} // namespace nfs::lua

NFS_BIND_CODE(0x00604e10, nfs::lua::ScriptVehicleOperations::SpeedKmh);
NFS_DIAGNOSTIC_CODE(0x00604e10, nfs::lua::ScriptVehicleOperations::SpeedKmh);
NFS_BIND_CODE(0x006053b0, nfs::lua::ScriptVehicleOperations::ForwardAlignment);
NFS_DIAGNOSTIC_CODE(0x006053b0, nfs::lua::ScriptVehicleOperations::ForwardAlignment);
NFS_BIND_CODE(0x0060ab30, nfs::lua::ScriptVehicleOperations::BlowEngine);
NFS_DIAGNOSTIC_CODE(0x0060ab30, nfs::lua::ScriptVehicleOperations::BlowEngine);
NFS_BIND_CODE(0x0060ab60, nfs::lua::ScriptVehicleOperations::SabotageEngine);
NFS_DIAGNOSTIC_CODE(0x0060ab60, nfs::lua::ScriptVehicleOperations::SabotageEngine);

NFS_BIND_CODE(0x0060ab90, nfs::lua::ScriptVehicleOperations::DistanceToRuntimeObject);
NFS_DIAGNOSTIC_CODE(0x0060ab90, nfs::lua::ScriptVehicleOperations::DistanceToRuntimeObject);
