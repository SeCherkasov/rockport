#include "game/ai/racing/aiactionrace.h"
#include "core/original.h"
#include "core/hook.h"

namespace nfs::ai {
long double RaceNosArgumentsEntry(AIActionRace* self, volatile RaceNosArguments* arguments) {
    return self->GetPotentialNos(*arguments);
}
long double RaceAccelerationArgumentsEntry(AIActionRace* self,
                                            volatile RaceAccelerationArguments* arguments) {
    return self->GetPotentialAcceleration(*arguments);
}
void NFS_THISCALL ComputeRacePotentials(void* self) {
    static_cast<AIActionRace*>(self)->ComputePotentials();
}
// Borrow the physical native argument cells; no floating loads in the bridge.
#define RACE_POTENTIAL_FRONT(bridge, cleanup) \
    asm volatile("lea 4(%%esp),%%eax\n\t" \
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t" \
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t" \
                 "call %P0\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\t" \
                 "ret $" #cleanup "\n\t" : : "i"(&bridge))
__attribute__((naked)) long double NFS_THISCALL RacePotentialNos(void*, float, unsigned char, float) {
    RACE_POTENTIAL_FRONT(RaceNosArgumentsEntry, 12);
}
__attribute__((naked)) long double NFS_THISCALL RacePotentialAcceleration(
    void*, unsigned, float, unsigned char, unsigned char) {
    RACE_POTENTIAL_FRONT(RaceAccelerationArgumentsEntry, 16);
}
#undef RACE_POTENTIAL_FRONT
}  // namespace nfs::ai
NFS_BIND_CODE(0x00407be0, nfs::ai::RacePotentialNos);
NFS_DIAGNOSTIC_CODE(0x00407be0, nfs::ai::RacePotentialNos);
NFS_BIND_CODE(0x00422080, nfs::ai::RacePotentialAcceleration);
NFS_DIAGNOSTIC_CODE(0x00422080, nfs::ai::RacePotentialAcceleration);
NFS_BIND_CODE(0x00428450, nfs::ai::ComputeRacePotentials);
NFS_DIAGNOSTIC_CODE(0x00428450, nfs::ai::ComputeRacePotentials);
