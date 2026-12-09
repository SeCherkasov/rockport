#include "game/ai/racing/aiactionrace.h"
#include "core/original.h"
#include "core/hook.h"

namespace nfs::ai {
void UpdateRaceAction(AIActionRace* self, const volatile float* elapsed) {
    self->Update(*elapsed);
}
float AdvanceRaceNavigation(AIActionRace* self,
                            const volatile RaceNavigationArguments* arguments) {
    return self->UpdateNavigation(*arguments);
}
unsigned char TestRaceSpeedTraps(AIActionRace* self,
                                const volatile RaceSpeedTrapArguments* arguments) {
    return self->CheckSpeedTraps(*arguments);
}
// Only a pointer to the original packet is passed. No numeric load occurs here.
#define RACE_PACKET_FRONT(bridge, cleanup) \
    asm volatile("lea 4(%%esp),%%eax\n\t" \
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t" \
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t" \
                 "call %P0\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\t" \
                 "ret $" #cleanup "\n\t" : : "i"(&bridge))

__attribute__((naked)) void NFS_THISCALL RaceActionUpdate(void*, float) {
    RACE_PACKET_FRONT(UpdateRaceAction, 4);
}
__attribute__((naked)) float NFS_THISCALL RaceActionUpdateNavigation(
    void*, unsigned, const float*) {
    RACE_PACKET_FRONT(AdvanceRaceNavigation, 8);
}
__attribute__((naked)) unsigned char NFS_THISCALL RaceActionCheckSpeedTraps(
    void*, float, float, float, unsigned) {
    RACE_PACKET_FRONT(TestRaceSpeedTraps, 16);
}
#undef RACE_PACKET_FRONT
}  // namespace nfs::ai
NFS_BIND_CODE(0x00428720, nfs::ai::RaceActionUpdate);
NFS_DIAGNOSTIC_CODE(0x00428720, nfs::ai::RaceActionUpdate);
NFS_BIND_CODE(0x00414960, nfs::ai::RaceActionUpdateNavigation);
NFS_DIAGNOSTIC_CODE(0x00414960, nfs::ai::RaceActionUpdateNavigation);
NFS_BIND_CODE(0x00414b30, nfs::ai::RaceActionCheckSpeedTraps);
NFS_DIAGNOSTIC_CODE(0x00414b30, nfs::ai::RaceActionCheckSpeedTraps);
