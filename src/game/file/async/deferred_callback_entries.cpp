#include "game/file/async/deferred_callback_queue.h"
#include "core/hook.h"

namespace nfs::file {
struct DeferredFileCallbackEntries {
    static unsigned __attribute__((naked, noinline)) Enqueue(unsigned, unsigned) {
        asm volatile(
            "pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset %%ebp,-8\n\t"
            "movl %%esp,%%ebp\n\t.cfi_def_cfa_register %%ebp\n\t"
            "andl $-16,%%esp\n\tsubl $12,%%esp\n\t"
            "leal 8(%%ebp),%%eax\n\tpushl %%eax\n\tcall %P[run]\n\t"
            "leave\n\t.cfi_restore %%ebp\n\t.cfi_def_cfa %%esp,4\n\tret"
            : : [run] "i"(&DeferredFileCallbackQueue::EnqueueIncoming) : "memory");
    }
};
}  // namespace nfs::file

NFS_BIND_CODE(0x0064ad40, nfs::file::DeferredFileCallbackEntries::Enqueue);
NFS_DIAGNOSTIC_CODE(0x0064ad40, nfs::file::DeferredFileCallbackEntries::Enqueue);
// Native 722420 is a direct JMP alias with the same two original stack words.
NFS_BIND_CODE(0x00722420, nfs::file::DeferredFileCallbackEntries::Enqueue);
NFS_DIAGNOSTIC_CODE(0x00722420, nfs::file::DeferredFileCallbackEntries::Enqueue);
