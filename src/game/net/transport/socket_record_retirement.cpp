#include "game/net/transport/socketrecordprefix.h"
#include "game/net/transport/cleanup_callbacks.h"
#include "game/net/transport/session_lock.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"

namespace nfs::net {
int NFS_STDCALL WSACloseEvent_862134(void* event);

namespace {
// Both global heads and interior +0 links are byte-aligned borrowed cells.
struct __attribute__((packed, may_alias)) RecordLinkCell {
    SocketRecordPrefix* volatile record;
};
struct __attribute__((packed, may_alias)) EventCell {
    void* volatile event;
};
static_assert(sizeof(RecordLinkCell) == 4 && alignof(RecordLinkCell) == 1);
static_assert(sizeof(EventCell) == 4 && alignof(EventCell) == 1);
}

int SocketRecordPrefix::Retire(SocketRecordPrefix* record) {
    if (!UnlinkLiveRecord(record)) return -1;
    ReleaseRecordResources(record);
    DeferRecordRelease(record);
    return 0;
}

int SocketRecordPrefix::RetireIfOwned(SocketRecordPrefix*) {
    asm volatile("pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset %%esi,-8\n\tmovl 8(%%esp),%%esi\n\t"
        "movb 0x15(%%esi),%%al\n\ttestb %%al,%%al\n\tjz 1f\n\t"
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[retire]\n\taddl $4,%%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t1: popl %%esi\n\t"
        ".cfi_adjust_cfa_offset -4\n\t.cfi_restore %%esi\n\tret"
        :: [retire] "i" (&Retire) : "eax", "ecx", "edx", "memory", "cc");
}

bool SocketRecordPrefix::UnlinkLiveRecord(SocketRecordPrefix* record) {
    SessionLock::Acquire(nullptr);
    auto* link = reinterpret_cast<RecordLinkCell*>(NFS_AT(bss_009C36FC));
    bool removed = false;
    if (link->record != nullptr) {
        for (;;) {
            // The initial empty test and the first loop read are distinct.
            auto* const next = link->record;
            if (next == record) {
                link->record = reinterpret_cast<SocketRecordPrefix*>(
                    static_cast<volatile SocketRecordPrefix*>(record)->link);
                removed = true;
                break;
            }
            link = reinterpret_cast<RecordLinkCell*>(next);
            if (link->record == nullptr) break;
        }
    }
    SessionLock::Release(nullptr);
    return removed;
}

void SocketRecordPrefix::ReleaseRecordResources(SocketRecordPrefix* record) {
    TransportCleanupCallbacks::ReleaseListHold();
    auto* const bytes = reinterpret_cast<unsigned char*>(record);
    SessionLock::Destroy(bytes + 0x64);
    auto* const event = reinterpret_cast<EventCell*>(bytes + 0x60);
    WSACloseEvent_862134(event->event);
    event->event = nullptr;
    static_cast<volatile SocketRecordPrefix*>(record)->socket = 0xffffffffu;
    *reinterpret_cast<volatile unsigned char*>(bytes + 0x14) = 0u;
}

void SocketRecordPrefix::DeferRecordRelease(SocketRecordPrefix* record) {
    SessionLock::Acquire(nullptr);
    auto* const head = reinterpret_cast<RecordLinkCell*>(NFS_AT(bss_009C3700));
    static_cast<volatile SocketRecordPrefix*>(record)->freeLink = head->record;
    head->record = record;
    SessionLock::Release(nullptr);
}

// Native 84A9A0: ESI record, no stack arguments, complete EAX status, RET0.
__attribute__((naked)) int RetireSocketRecord_84a9a0() {
    asm volatile("pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[retire]\n\taddl $4,%%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\tret"
        :: [retire] "i" (&SocketRecordPrefix::Retire)
        : "eax", "ecx", "edx", "memory", "cc");
}
}  // namespace nfs::net

NFS_BIND_CODE(0x0084a9a0, nfs::net::RetireSocketRecord_84a9a0);
NFS_DIAGNOSTIC_CODE(0x0084a9a0, nfs::net::RetireSocketRecord_84a9a0);
NFS_BIND_CODE(0x0084af70, nfs::net::SocketRecordPrefix::RetireIfOwned);
NFS_DIAGNOSTIC_CODE(0x0084af70, nfs::net::SocketRecordPrefix::RetireIfOwned);
