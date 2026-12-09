#include "game/net/transport/socketrecordprefix.h"
#include "game/net/transport/session_lock.h"
#include "game/memory/heap/general_heap.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"

namespace nfs::time { unsigned TickCount(); }

namespace nfs::net {

// 84AA40 reads original S4 only after TickCount and Acquire have returned.
// At completion it overwrites that same cell and tail-transfers Release's
// full physical EAX reply to the original caller, retaining cdecl cleanup.
unsigned SocketRecordPrefix::SweepTimers(void**) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %P[sweep]\n\t"
        "addl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
        "movl $0,4(%%esp)\n\tjmp %P[release]"
        :: [sweep] "i" (&SweepBorrowedHead), [release] "i" (&SessionLock::Release)
        : "eax", "ecx", "edx", "memory", "cc");
}

__attribute__((noipa, force_align_arg_pointer))
void SocketRecordPrefix::SweepBorrowedHead(void** const volatile* listHeadCell) {
    unsigned now = ::nfs::time::TickCount();
    SessionLock::Acquire(nullptr);
    void** const listHead = *listHeadCell;
    auto* node = *reinterpret_cast<SocketRecordPrefix* volatile*>(listHead);
    while (node != nullptr) {
        node->FireTimerIfDue(now);
        node = reinterpret_cast<SocketRecordPrefix*>(
            static_cast<volatile SocketRecordPrefix*>(node)->link);
    }
    ReleaseDeferredRecords();
}

void SocketRecordPrefix::FireTimerIfDue(unsigned& now) {
    auto* const observed = static_cast<volatile SocketRecordPrefix*>(this);
    const unsigned interval = observed->period;
    if (interval == 0u) return;
    auto* const handler = reinterpret_cast<SocketRecordNotification*>(observed->callback);
    if (handler == nullptr) return;
    const unsigned last = observed->stamp;
    if (last == 0xffffffffu || now - last <= interval) return;

    const unsigned carried = observed->payload;
    observed->stamp = 0xffffffffu;
    handler(this, 0u, carried);
    now = ::nfs::time::TickCount();
    observed->stamp = now;
}

void SocketRecordPrefix::ReleaseDeferredRecords() {
    auto* const head = reinterpret_cast<SocketRecordPrefix* volatile*>(
        NFS_AT(bss_009C3700));
    auto* dead = *head;
    while (dead != nullptr) {
        // Unlink before release; the release may publish another deferred node.
        *head = reinterpret_cast<SocketRecordPrefix*>(
            static_cast<volatile SocketRecordPrefix*>(dead)->freeLink);
        ::nfs::memory::GeneralHeap::Free(dead);
        dead = *head;
    }
}
}  // namespace nfs::net

NFS_BIND_CODE(0x0084aa40, nfs::net::SocketRecordPrefix::SweepTimers);
NFS_DIAGNOSTIC_CODE(0x0084aa40, nfs::net::SocketRecordPrefix::SweepTimers);
