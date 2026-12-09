#include "game/race/status/race_status.h"
#include "core/original.h"
#include "core/hook.h"

namespace nfs::race {
void UpdateFrameIncoming(RaceStatus* owner, volatile unsigned* scratch) {
    owner->UpdateFrame(*scratch);
}
__attribute__((naked, noipa))
void NFS_THISCALL StepRaceFrame_602c80(void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        :: [body] "i"(&UpdateFrameIncoming) : "memory");
}
}
NFS_BIND_CODE(0x00602c80, nfs::race::StepRaceFrame_602c80);
NFS_DIAGNOSTIC_CODE(0x00602c80, nfs::race::StepRaceFrame_602c80);
