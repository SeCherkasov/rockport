#include "game/world/roads/wroadnav.h"
#include "game/ai/racing/aiactionrace.h"
#include "core/original.h"
#include "core/hook.h"

namespace nfs::ai {
// Native407730 keeps mode/scale/heading pending across the position callback.
__attribute__((naked)) void AIActionRace::SeatNavigator(world::WRoadNav*, void*, float*) {
    asm volatile(
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\t"
        "push %%edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 7,-12\n\t"
        "mov 12(%%esp),%%esi\n\tmov 16(%%esp),%%ecx\n\tmov 20(%%esp),%%edi\n\t"
        "push $0x3f800000\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push $1\n\t.cfi_adjust_cfa_offset 4\n\t"
        "movl $2,0x78(%%esi)\n\tmov (%%ecx),%%edx\n\t"
        "push %%edi\n\t.cfi_adjust_cfa_offset 4\n\tcall *0x20(%%edx)\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\tmov %%esi,%%ecx\n\t"
        "call %c[initialize]\n\t.cfi_adjust_cfa_offset -16\n\t"
        "pop %%edi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 7\n\t"
        "pop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\tret\n\t" : : [initialize] "i"(&world::WRoadNav::InitializeAtPoint) : "memory");
}

__attribute__((naked)) void AIActionRace::DiscardReadback(void*) {
    asm volatile("mov 4(%esp),%ecx\n\tmov (%ecx),%eax\n\t"
                 "call *0x84(%eax)\n\tfstp %st(0)\n\tret\n\t");
}

// FST publishes the rounded observation while the original x87 value stays live.
// FCOM status is sampled after that FST, as at 42F0AC..42F0D7.
__attribute__((naked)) unsigned char AIActionRace::CaptureOpeningMeasure(AIActionRace*) {
    asm volatile(
        "push %esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\t"
        "mov 8(%esp),%esi\n\tmov 0x3c(%esi),%ecx\n\tmov (%ecx),%eax\n\t"
        "call *0x90(%eax)\n\tfcoms " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\t"
        "fsts 0x7c(%esi)\n\tmovl $0,0x78(%esi)\n\tmovl $0,0xa4(%esi)\n\t"
        "fnstsw %ax\n\ttest $0x41,%ah\n\tjz 1f\n\t"
        "fstp %st(0)\n\tflds " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\t"
        "1: mov 0x66(%esi),%al\n\tfstps 0x58(%esi)\n\t"
        "movl $0,0xa8(%esi)\n\t"
        "pop %esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\tret\n\t");
}

unsigned char NFS_THISCALL RaceActionCanBeAttempted(void* self, unsigned /*unused*/) {
    return static_cast<AIActionRace*>(self)->CanBeAttempted();
}
void NFS_THISCALL RaceActionBegin(void* self, unsigned /*unused*/) {
    static_cast<AIActionRace*>(self)->BeginAction();
}
void NFS_THISCALL RaceActionFinish(void* self, unsigned /*unused*/) {
    static_cast<AIActionRace*>(self)->FinishAction();
}
}  // namespace nfs::ai

NFS_BIND_CODE(0x004076b0, nfs::ai::RaceActionCanBeAttempted);
NFS_DIAGNOSTIC_CODE(0x004076b0, nfs::ai::RaceActionCanBeAttempted);
NFS_BIND_CODE(0x0042ef90, nfs::ai::RaceActionBegin);
NFS_DIAGNOSTIC_CODE(0x0042ef90, nfs::ai::RaceActionBegin);
NFS_BIND_CODE(0x00407790, nfs::ai::RaceActionFinish);
NFS_DIAGNOSTIC_CODE(0x00407790, nfs::ai::RaceActionFinish);

namespace nfs::ai {

template <unsigned Offset>
void* NFS_THISCALL DeleteAIActionRaceFromInterface(void* face, unsigned flags) {
    void* const owner = static_cast<char*>(face) - Offset;
    return AIActionRace::Delete(static_cast<AIActionRace*>(owner), flags);
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x00413ed0, nfs::ai::DeleteAIActionRaceFromInterface<0x08u>);
NFS_DIAGNOSTIC_CODE(0x00413ed0, nfs::ai::DeleteAIActionRaceFromInterface<0x08u>);
