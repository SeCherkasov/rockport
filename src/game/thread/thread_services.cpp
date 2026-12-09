#include "game/thread/thread_services.h"
#include "game/thread/cooperative_timers.h"
#include "game/file/bfile_system.h"
#include "core/hook.h"

namespace nfs::thread {
unsigned ThreadServices::ServicePendingFiles() {
    if (*reinterpret_cast<volatile int*>(file::kPendingTotal) == 0) return 0;
    CooperativeTimers::Service();
    unsigned reply;
    // The native tail preserves the completion service's physical EAX without
    // assigning a return type to that void service.
    asm volatile("call %P[service]" : "=a"(reply)
                 : [service] "i"(&file::BFileSystem::ServiceCompletions)
                 : "ecx", "edx", "cc", "memory",
                   "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return reply;
}
}  // namespace nfs::thread

NFS_BIND_CODE(0x0065ea20, nfs::thread::ThreadServices::ServicePendingFiles);
NFS_DIAGNOSTIC_CODE(0x0065ea20, nfs::thread::ThreadServices::ServicePendingFiles);
