#include "game/ai/actions/action.h"
#include "core/hook.h"

namespace nfs::ai {
struct ActionLifecycleEntries {
    static void* Initialize(AIAction* action, const unsigned* const* ownerCell,
                            const unsigned* priorityCell) {
        return action->InitializeArguments(*ownerCell, *priorityCell);
    }
};

__attribute__((naked)) void* NFS_THISCALL Construct_418d90(
    void*, const unsigned*, unsigned) {
    asm volatile("lea 8(%%esp),%%eax\n\tpush %%eax\n\t"
                 "lea 8(%%esp),%%eax\n\tpush %%eax\n\t"
                 "push %%ecx\n\tcall %P0\n\tlea 12(%%esp),%%esp\n\tret $8"
                 :: "i"(&ActionLifecycleEntries::Initialize));
}

// Default restart policy in the AIAction table, with an AL-only reply.
__attribute__((naked, noipa)) bool NFS_THISCALL ShouldRestartWhenFinished(AIAction*) {
    asm volatile("xorb %%al, %%al\n\tret" ::: "eax", "cc");
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x00418d90, nfs::ai::Construct_418d90);
NFS_DIAGNOSTIC_CODE(0x00418d90, nfs::ai::Construct_418d90);
NFS_BIND_CODE(0x00410cd0, nfs::ai::ShouldRestartWhenFinished);
NFS_DIAGNOSTIC_CODE(0x00410cd0, nfs::ai::ShouldRestartWhenFinished);
