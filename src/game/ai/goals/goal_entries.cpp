#include "game/ai/goals/goal.h"
#include "core/hook.h"

namespace nfs::ai {
struct GoalEntries {
    static void Add(Goal* goal, const char** name) { goal->AddActionArgument(*name); }
};
// AddAction restores ECX and replaces the caller's physical name word.
__attribute__((naked)) void NFS_THISCALL AddAction_43b530(void*, const char*) {
    asm volatile("push %%ecx\n\tlea 8(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\tcall %P0\n\t"
                 "lea 8(%%esp),%%esp\n\tpop %%ecx\n\tret $4"
                 :: "i"(&GoalEntries::Add));
}
void NFS_THISCALL Goal::ChooseActionEntry(Goal*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\tcall %P0\n\t"
                 "lea 8(%%esp),%%esp\n\tret $4"
                 :: "i"(&ChooseActionArgument) : "memory");
}
}  // namespace nfs::ai
NFS_BIND_CODE(0x0043b530, nfs::ai::AddAction_43b530);
NFS_DIAGNOSTIC_CODE(0x0043b530, nfs::ai::AddAction_43b530);
NFS_BIND_CODE(0x0042b070, nfs::ai::Goal::ChooseActionEntry);
NFS_DIAGNOSTIC_CODE(0x0042b070, nfs::ai::Goal::ChooseActionEntry);
