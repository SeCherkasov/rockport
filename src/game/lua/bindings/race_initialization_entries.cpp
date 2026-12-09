#include "game/lua/bindings/race_initialization.h"
#include "core/hook.h"

namespace nfs::lua {
// Reset and opponent callbacks precede the first read of this original cell.
__attribute__((naked, noipa)) void RaceInitialization::Initialize(void*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&InitializeIncoming) : "memory");
}
} // namespace nfs::lua
NFS_BIND_CODE(0x0061dbe0, nfs::lua::RaceInitialization::Initialize);
NFS_DIAGNOSTIC_CODE(0x0061dbe0, nfs::lua::RaceInitialization::Initialize);
