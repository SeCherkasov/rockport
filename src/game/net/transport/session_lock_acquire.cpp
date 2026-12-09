#include "game/net/transport/session_lock.h"
#include "core/hook.h"
#include "core/original.h"
#include "platform/imports.h"

namespace nfs::net {
namespace {
using SectionCall = unsigned NFS_STDCALL(void*);
using ExchangeCall = int NFS_STDCALL(void*, int);
using ThreadCall = unsigned NFS_STDCALL();
using SleepCall = void NFS_STDCALL(unsigned);

template <class Fn>
__attribute__((always_inline)) inline Fn* FreshImport(unsigned slot) {
    return *reinterpret_cast<Fn* volatile*>(slot);
}
unsigned CurrentThread() {
    return FreshImport<ThreadCall>(NFS_IMPORT_AT(GetCurrentThreadId))();
}
unsigned IncreaseRecursion(SessionLock& lock) {
    const unsigned depth = lock.recursion + 1u;
    lock.recursion = depth;
    return depth;
}
unsigned RecordWokenOwner(SessionLock& lock) {
    const unsigned thread = CurrentThread();
    lock.ownerThread = thread;
    IncreaseRecursion(lock);
    return thread;
}
}

// 84BD60 borrows the original S4 cell. A failed wait can change the record
// selected for the next immediate attempt; the blocking record stays held.
unsigned SessionLock::Acquire(void*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %P[run]\n\t"
        "addl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: [run] "i" (&AcquireBorrowed) : "eax", "ecx", "edx", "memory", "cc");
}

__attribute__((noipa, force_align_arg_pointer))
unsigned SessionLock::AcquireBorrowed(void* const volatile* recordCell) {
    void* currentRecord = *recordCell;
    SessionLock& blocking = Choose(currentRecord);
    SectionCall* const enter = FreshImport<SectionCall>(NFS_IMPORT_AT(EnterCriticalSection));
    ExchangeCall* const exchange = FreshImport<ExchangeCall>(NFS_IMPORT_AT(InterlockedExchange));

    for (;;) {
        SessionLock& current = Choose(currentRecord);
        // The owner word is fresh after the thread-ID callback.
        const unsigned thread = CurrentThread();
        if (current.ownerThread == thread) return IncreaseRecursion(current);

        if (exchange(const_cast<unsigned*>(&current.claimed), 1) == 0) {
            enter(current.Section());
            current.ownerThread = CurrentThread();
            return IncreaseRecursion(current);
        }

        // Both the wait and its second claim use the initially chosen record,
        // even after a retry has selected a different immediate-attempt record.
        enter(blocking.Section());
        if (exchange(const_cast<unsigned*>(&blocking.claimed), 1) == 0) {
            return RecordWokenOwner(blocking);
        }
        FreshImport<SectionCall>(NFS_IMPORT_AT(LeaveCriticalSection))(blocking.Section());
        FreshImport<SleepCall>(NFS_IMPORT_AT(Sleep))(1u);
        currentRecord = *recordCell;
    }
}
}  // namespace nfs::net

NFS_BIND_CODE(0x0084bd60, nfs::net::SessionLock::Acquire);
NFS_DIAGNOSTIC_CODE(0x0084bd60, nfs::net::SessionLock::Acquire);
