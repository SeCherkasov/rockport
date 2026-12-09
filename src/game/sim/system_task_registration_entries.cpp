#include "game/sim/system.h"
#include "game/sim/system_task_registration_arguments.h"
#include "game/sim/tasks/simtask.h"
#include "core/hook.h"

namespace nfs::sim {
// Only the accepted constructor consumes these five raw words. Its RET20
// removes them; the physical ECX/EDX reply is captured before any C++ work.
__attribute__((naked, noipa)) SimTask* ConstructSystemTaskWords(
    [[maybe_unused]] void* storage,
    [[maybe_unused]] const SystemTaskConstructionWords* words,
    [[maybe_unused]] SystemTaskReply* reply) {
    asm volatile("push %%ebx\n\t"
                 ".cfi_adjust_cfa_offset 4\n\t.cfi_offset 3,-8\n\t"
                 "mov 8(%%esp),%%ecx\n\tmov 12(%%esp),%%eax\n\t"
                 "mov 16(%%esp),%%ebx\n\t"
                 "push 16(%%eax)\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push 12(%%eax)\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push 8(%%eax)\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push 4(%%eax)\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push (%%eax)\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "mov 4(%%eax),%%edx\n\tmov %%ecx,%%eax\n\tcall %P0\n\t"
                 ".cfi_adjust_cfa_offset -20\n\t"
                 "mov %%ecx,(%%ebx)\n\tmov %%edx,4(%%ebx)\n\t"
                 "pop %%ebx\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 3\n\t"
                 "ret" : : "i"(&SimTask_SimTask));
    __builtin_unreachable();
}

struct SystemTaskRegistrationEntry {
    __attribute__((noipa, force_align_arg_pointer)) static unsigned Invoke(
        SimSystem* owner, SystemTaskArguments& arguments, SystemTaskReply& reply) {
        return owner->AddTaskArguments(arguments, reply);
    }
};
}  // namespace nfs::sim

namespace nfs::attrib {
// Borrow original stack+4..+20 and restore the explicit physical reply. No
// float argument value is evaluated by this front or its aligned helper.
__attribute__((naked)) unsigned NFS_THISCALL SpawnKeyedNode_6ed0f0(
    [[maybe_unused]] void* self, [[maybe_unused]] const unsigned* key,
    [[maybe_unused]] float level, [[maybe_unused]] unsigned receiver,
    [[maybe_unused]] float rate, [[maybe_unused]] unsigned flags) {
    asm volatile("sub $20,%%esp\n\t.cfi_adjust_cfa_offset 20\n\t"
                 "mov %%ecx,(%%esp)\n\tmov %%edx,4(%%esp)\n\t"
                 "lea 24(%%esp),%%eax\n\tlea (%%esp),%%edx\n\t"
                 "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\t"
                 "lea 12(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -12\n\t"
                 "mov (%%esp),%%ecx\n\tmov 4(%%esp),%%edx\n\t"
                 "lea 12(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -12\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $20"
                 : : "i"(&sim::SystemTaskRegistrationEntry::Invoke));
    __builtin_unreachable();
}
}  // namespace nfs::attrib
NFS_BIND_CODE(0x006ed0f0, nfs::attrib::SpawnKeyedNode_6ed0f0);
NFS_DIAGNOSTIC_CODE(0x006ed0f0, nfs::attrib::SpawnKeyedNode_6ed0f0);
