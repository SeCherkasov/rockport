#include "game/lua/bindings/race_vehicle_candidates.h"
#include "core/hook.h"

namespace nfs::lua {
__attribute__((naked, noipa)) bool RaceVehicleCandidates::Select(
    containers::NodeList*, unsigned, const unsigned*) {
    asm volatile("pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tandl $-16,%%esp\n\t"
        "subl $12,%%esp\n\tleal 8(%%ebp),%%eax\n\tpushl %%eax\n\tcall %P[callee]\n\t"
        "movl %%ebp,%%esp\n\tpopl %%ebp\n\t.cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret"
        : : [callee] "i"(&RaceVehicleCandidates::SelectIncoming) : "memory");
}
} // namespace nfs::lua
NFS_BIND_CODE(0x0061d8e0, nfs::lua::RaceVehicleCandidates::Select);
NFS_DIAGNOSTIC_CODE(0x0061d8e0, nfs::lua::RaceVehicleCandidates::Select);
