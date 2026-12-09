#include "game/sim/system.h"
#include "core/hook.h"

namespace nfs::sim {
void NFS_THISCALL SimSystem_RunAllTasks(void* self,unsigned carried) { static_cast<SimSystem*>(self)->RunAllTasks(carried); }
struct SystemTaskExecutionEntry {
    __attribute__((noipa)) static unsigned char Invoke(
        SimSystem* owner, void* which, void* const volatile& subject) {
        return owner->OnTaskArgument(which, subject);
    }
};
// The physical thiscall entry borrows the incoming subject at entry ESP+8.
// No value copy may cross FetchCameras before the dynamics stage reads it.
__attribute__((naked)) unsigned char NFS_THISCALL SimSystem_OnTask(
    [[maybe_unused]] void* self, [[maybe_unused]] void* which,
    [[maybe_unused]] void* subject) {
    asm volatile("lea 8(%%esp),%%eax\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push 8(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tlea 12(%%esp),%%esp\n\t"
                 ".cfi_adjust_cfa_offset -12\n\tret $8"
                 : : "i"(&SystemTaskExecutionEntry::Invoke));
    __builtin_unreachable();
}
}
NFS_BIND_CODE(0x006ed070,nfs::sim::SimSystem_RunAllTasks);
NFS_DIAGNOSTIC_CODE(0x006ed070,nfs::sim::SimSystem_RunAllTasks);
NFS_BIND_CODE(0x006f0eb0,nfs::sim::SimSystem_OnTask);
NFS_DIAGNOSTIC_CODE(0x006f0eb0,nfs::sim::SimSystem_OnTask);
