#include "game/sim/tasks/simtask.h"
#include "game/sim/tasks/task_queue.h"

#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::sim {
struct TaskQueueEntry {
    __attribute__((noipa, force_align_arg_pointer)) static void Run(
        SimTask* task, unsigned amountBits, unsigned weightBits) {
        TaskQueue::RunFromEncoded(task, amountBits, weightBits);
    }
    __attribute__((noipa, force_align_arg_pointer)) static void Unlink(SimTask* task, unsigned* registers) {
        TaskQueue::UnlinkRegisters(task, registers);
    }
};
// The empty native walk leaves all three incoming scratch registers intact.
// On the nonempty path, forward the two encoded words without touching x87.
__attribute__((naked)) void RunTaskQueue(unsigned, unsigned) {
    asm volatile("push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\t"
                 "mov %0,%%esi\n\ttest %%esi,%%esi\n\t"
                 "jz 1f\n\tpush 12(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push 12(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P1\n\tlea 12(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -12\n"
                 "1:\tpop %%esi\n\t.cfi_restore 6\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : "m"(*reinterpret_cast<SimTask* volatile*>(NFS_AT(bss_009885D0))), "i"(&TaskQueueEntry::Run));
    __builtin_unreachable();
}
void ShutdownTaskQueue() { TaskQueue::Shutdown(); }
void CollectTaskQueue() { TaskQueue::Collect(); }
}
namespace nfs::leaf18 {
// Native EAX=next; ECX=self or previous; EDX is overwritten only with a
// previous link. The result cells isolate that contract from C++ scratch use.
__attribute__((naked)) void NFS_THISCALL Unlink_6ecd50(void*) {
    asm volatile("sub $12,%%esp\n\t.cfi_adjust_cfa_offset 12\n\t"
                 "mov %%edx,8(%%esp)\n\t"
                 "mov %%esp,%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tlea 8(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
                 "pop %%eax\n\t.cfi_adjust_cfa_offset -4\n\t"
                 "pop %%ecx\n\t.cfi_adjust_cfa_offset -4\n\t"
                 "pop %%edx\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : "i"(&sim::TaskQueueEntry::Unlink));
    __builtin_unreachable();
}
}
NFS_BIND_CODE(0x006ece60, nfs::sim::RunTaskQueue);
NFS_DIAGNOSTIC_CODE(0x006ece60, nfs::sim::RunTaskQueue);
NFS_BIND_CODE(0x006ecd50, nfs::leaf18::Unlink_6ecd50);
NFS_DIAGNOSTIC_CODE(0x006ecd50, nfs::leaf18::Unlink_6ecd50);
NFS_BIND_CODE(0x006f4380, nfs::sim::ShutdownTaskQueue);
NFS_DIAGNOSTIC_CODE(0x006f4380, nfs::sim::ShutdownTaskQueue);
NFS_BIND_CODE(0x006f43c0, nfs::sim::CollectTaskQueue);
NFS_DIAGNOSTIC_CODE(0x006f43c0, nfs::sim::CollectTaskQueue);
