#include "game/runtime/locale/wall_clock.h"
#include "core/hook.h"

namespace nfs::runtime {
__attribute__((naked, noipa)) void WallClock::Read(WallClockRecord*) {
    asm volatile(
        "leal 4(%%esp),%%eax\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\t"
        "addl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
        "ret\n\t"
        : : [body] "i"(&WallClock::ReadIncoming) : "memory");
}
} // namespace nfs::runtime
NFS_BIND_CODE(0x007cb9d0, nfs::runtime::WallClock::Read);
NFS_DIAGNOSTIC_CODE(0x007cb9d0, nfs::runtime::WallClock::Read);
