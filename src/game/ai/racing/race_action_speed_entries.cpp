#include "game/ai/racing/aiactionrace.h"
#include "core/original.h"
#include "core/hook.h"

namespace nfs::ai {
long double RaceSpeedArgumentsEntry(AIActionRace* self, volatile RaceSpeedArguments* arguments) {
    return self->GetPotentialSpeed(*arguments);
}
// Road, skill and direct remain the actual incoming cells. Strength later
// replaces road, and callbacks may modify the two words subsequently reread.
__attribute__((naked)) long double NFS_THISCALL RacePotentialSpeed(void*, unsigned, unsigned, unsigned char) {
    asm volatile("lea 4(%%esp),%%eax\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
                 "ret $12\n\t" : : "i"(&RaceSpeedArgumentsEntry));
}
}  // namespace nfs::ai
NFS_BIND_CODE(0x004141d0, nfs::ai::RacePotentialSpeed);
NFS_DIAGNOSTIC_CODE(0x004141d0, nfs::ai::RacePotentialSpeed);
