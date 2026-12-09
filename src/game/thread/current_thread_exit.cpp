#include "game/thread/current_thread.h"
#include "game/thread/thread_handle_registry.h"
#include "game/thread/worker_record_pool.h"
#include "game/thread/worker_task.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::thread {
// Native CRT allocation, TLS teardown and EH retain their existing boundary.
void EndThread_85d7f0(unsigned code);
namespace {
unsigned __attribute__((noipa, optimize("no-omit-frame-pointer")))
ExitIncoming(const volatile unsigned* actualCode) {
    WorkerTaskRecord* const record = WorkerRecordPool::FindByHandle(CurrentThread::Handle());
    // Native captures this once after FindByHandle, before any release callback.
    const unsigned code = *actualCode;
    unsigned reply;
    // The TLS-publication packet remains pending through the CRT exit call.
    asm volatile("test %%edi,%%edi\n\tjz 1f\n\tmov %%esi,8(%%edi)\n\t"
                 "mov %%edi,%%ecx\n\tcall %P[release]\n\t1: push $1\n\t"
                 "push $0\n\tcall %P[publish]\n\tpush %%esi\n\t"
                 "call %P[end]\n\tadd $12,%%esp"
                 : "=a"(reply)
                 : "S"(code), "D"(record), [release] "i"(&WorkerRecordPool::Release),
                   [publish] "i"(&ThreadHandleRegistry::Publish), [end] "i"(&EndThread_85d7f0)
                 : "ecx", "edx", "cc", "memory",
                   "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return reply;
}
}  // namespace

unsigned CurrentThread::Exit(unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 :: "i"(&ExitIncoming) : "memory");
}

unsigned CurrentThread::End() {
    asm volatile("push $0\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "add $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 :: "i"(&EndThread_85d7f0) : "memory");
}
}  // namespace nfs::thread

NFS_BIND_CODE(0x0083527d, nfs::thread::CurrentThread::Exit);
NFS_DIAGNOSTIC_CODE(0x0083527d, nfs::thread::CurrentThread::Exit);
NFS_BIND_CODE(0x007ec446, nfs::thread::CurrentThread::End);
NFS_DIAGNOSTIC_CODE(0x007ec446, nfs::thread::CurrentThread::End);
