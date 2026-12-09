#include "game/ai/goals/goal.h"
#include "core/hook.h"

namespace nfs::ai {
struct GoalLifecycleEntries {
    template<GoalProfile Profile> static Goal* Initialize(Goal* goal, const unsigned* owner) {
        return goal->InitializeArgument(*owner, Profile);
    }
};
__attribute__((naked)) void* NFS_THISCALL Construct_43b5c0(void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\tcall %P0\n\t"
                 "lea 8(%%esp),%%esp\n\tret $4"
                 :: "i"(&GoalLifecycleEntries::Initialize<GoalProfile::Idle>));
}
__attribute__((naked)) void* NFS_THISCALL Construct_43b670(void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\tcall %P0\n\t"
                 "lea 8(%%esp),%%esp\n\tret $4"
                 :: "i"(&GoalLifecycleEntries::Initialize<GoalProfile::Traffic>));
}
__attribute__((naked)) void* NFS_THISCALL Construct_43b730(void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\tcall %P0\n\t"
                 "lea 8(%%esp),%%esp\n\tret $4"
                 :: "i"(&GoalLifecycleEntries::Initialize<GoalProfile::TrafficDamage>));
}
__attribute__((naked)) void* NFS_THISCALL Construct_43b800(void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\tcall %P0\n\t"
                 "lea 8(%%esp),%%esp\n\tret $4"
                 :: "i"(&GoalLifecycleEntries::Initialize<GoalProfile::ConditionalTraffic>));
}
__attribute__((naked)) void* NFS_THISCALL Construct_43b8c0(void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\tcall %P0\n\t"
                 "lea 8(%%esp),%%esp\n\tret $4"
                 :: "i"(&GoalLifecycleEntries::Initialize<GoalProfile::Recovery>));
}
__attribute__((naked)) void* NFS_THISCALL Construct_43b9b0(void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\tcall %P0\n\t"
                 "lea 8(%%esp),%%esp\n\tret $4"
                 :: "i"(&GoalLifecycleEntries::Initialize<GoalProfile::Pursuit>));
}
__attribute__((naked)) void* NFS_THISCALL Construct_43bab0(void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\tcall %P0\n\t"
                 "lea 8(%%esp),%%esp\n\tret $4"
                 :: "i"(&GoalLifecycleEntries::Initialize<GoalProfile::PursuitVariant2>));
}
__attribute__((naked)) void* NFS_THISCALL Construct_43bc10(void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\tcall %P0\n\t"
                 "lea 8(%%esp),%%esp\n\tret $4"
                 :: "i"(&GoalLifecycleEntries::Initialize<GoalProfile::PursuitVariant3>));
}
__attribute__((naked)) void* NFS_THISCALL Construct_43bd10(void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\tcall %P0\n\t"
                 "lea 8(%%esp),%%esp\n\tret $4"
                 :: "i"(&GoalLifecycleEntries::Initialize<GoalProfile::OffsetRace>));
}
__attribute__((naked)) void* NFS_THISCALL Construct_43be50(void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\tcall %P0\n\t"
                 "lea 8(%%esp),%%esp\n\tret $4"
                 :: "i"(&GoalLifecycleEntries::Initialize<GoalProfile::Stop>));
}
__attribute__((naked)) void* NFS_THISCALL Construct_43bed0(void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\tcall %P0\n\t"
                 "lea 8(%%esp),%%esp\n\tret $4"
                 :: "i"(&GoalLifecycleEntries::Initialize<GoalProfile::Race>));
}
__attribute__((naked)) void* NFS_THISCALL Construct_43bfc0(void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\tcall %P0\n\t"
                 "lea 8(%%esp),%%esp\n\tret $4"
                 :: "i"(&GoalLifecycleEntries::Initialize<GoalProfile::HelicopterPursuit>));
}
__attribute__((naked)) void* NFS_THISCALL Construct_43c090(void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\tcall %P0\n\t"
                 "lea 8(%%esp),%%esp\n\tret $4"
                 :: "i"(&GoalLifecycleEntries::Initialize<GoalProfile::HelicopterExit>));
}
__attribute__((naked)) void* NFS_THISCALL Construct_43c160(void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\tcall %P0\n\t"
                 "lea 8(%%esp),%%esp\n\tret $4"
                 :: "i"(&GoalLifecycleEntries::Initialize<GoalProfile::RaceRecovery>));
}
void NFS_THISCALL Destroy_4352f0(void* self) { static_cast<Goal*>(self)->Destroy(); }
}  // namespace nfs::ai
NFS_BIND_CODE(0x0043b5c0, nfs::ai::Construct_43b5c0);
NFS_DIAGNOSTIC_CODE(0x0043b5c0, nfs::ai::Construct_43b5c0);
NFS_BIND_CODE(0x0043b670, nfs::ai::Construct_43b670);
NFS_DIAGNOSTIC_CODE(0x0043b670, nfs::ai::Construct_43b670);
NFS_BIND_CODE(0x0043b730, nfs::ai::Construct_43b730);
NFS_DIAGNOSTIC_CODE(0x0043b730, nfs::ai::Construct_43b730);
NFS_BIND_CODE(0x0043b800, nfs::ai::Construct_43b800);
NFS_DIAGNOSTIC_CODE(0x0043b800, nfs::ai::Construct_43b800);
NFS_BIND_CODE(0x0043b8c0, nfs::ai::Construct_43b8c0);
NFS_DIAGNOSTIC_CODE(0x0043b8c0, nfs::ai::Construct_43b8c0);
NFS_BIND_CODE(0x0043b9b0, nfs::ai::Construct_43b9b0);
NFS_DIAGNOSTIC_CODE(0x0043b9b0, nfs::ai::Construct_43b9b0);
NFS_BIND_CODE(0x0043bab0, nfs::ai::Construct_43bab0);
NFS_DIAGNOSTIC_CODE(0x0043bab0, nfs::ai::Construct_43bab0);
NFS_BIND_CODE(0x0043bc10, nfs::ai::Construct_43bc10);
NFS_DIAGNOSTIC_CODE(0x0043bc10, nfs::ai::Construct_43bc10);
NFS_BIND_CODE(0x0043bd10, nfs::ai::Construct_43bd10);
NFS_DIAGNOSTIC_CODE(0x0043bd10, nfs::ai::Construct_43bd10);
NFS_BIND_CODE(0x0043be50, nfs::ai::Construct_43be50);
NFS_DIAGNOSTIC_CODE(0x0043be50, nfs::ai::Construct_43be50);
NFS_BIND_CODE(0x0043bed0, nfs::ai::Construct_43bed0);
NFS_DIAGNOSTIC_CODE(0x0043bed0, nfs::ai::Construct_43bed0);
NFS_BIND_CODE(0x0043bfc0, nfs::ai::Construct_43bfc0);
NFS_DIAGNOSTIC_CODE(0x0043bfc0, nfs::ai::Construct_43bfc0);
NFS_BIND_CODE(0x0043c090, nfs::ai::Construct_43c090);
NFS_DIAGNOSTIC_CODE(0x0043c090, nfs::ai::Construct_43c090);
NFS_BIND_CODE(0x0043c160, nfs::ai::Construct_43c160);
NFS_DIAGNOSTIC_CODE(0x0043c160, nfs::ai::Construct_43c160);
NFS_BIND_CODE(0x004352f0, nfs::ai::Destroy_4352f0);
NFS_DIAGNOSTIC_CODE(0x004352f0, nfs::ai::Destroy_4352f0);
