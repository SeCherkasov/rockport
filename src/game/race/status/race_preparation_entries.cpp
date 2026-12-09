#include "game/race/status/race_status.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::race::race_preparation {
void NFS_THISCALL Reset(void* owner) {
    static_cast<RaceStatus*>(owner)->ResetRaceProgress();
}
void EnterBinBorrowed(RaceStatus* owner, const volatile unsigned* number) {
    owner->EnterBin(*number);
}
__attribute__((naked, noipa)) void NFS_THISCALL EnterBin(void*, unsigned) {
    // The public original formal survives road callbacks before its late read.
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 :: "i"(&EnterBinBorrowed) : "memory");
}
} // namespace nfs::race::race_preparation
NFS_BIND_CODE(0x005ffd80, nfs::race::race_preparation::Reset);
NFS_DIAGNOSTIC_CODE(0x005ffd80, nfs::race::race_preparation::Reset);
NFS_BIND_CODE(0x00602bb0, nfs::race::race_preparation::EnterBin);
NFS_DIAGNOSTIC_CODE(0x00602bb0, nfs::race::race_preparation::EnterBin);
