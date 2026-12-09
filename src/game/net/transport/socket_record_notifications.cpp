#include "game/net/transport/socketrecordprefix.h"
#include "core/hook.h"

namespace nfs::net {

// The native entry reloads these five physical words between publications.
struct __attribute__((packed, may_alias)) SocketNotificationArguments {
    SocketRecordPrefix* volatile record;
    volatile unsigned eventMask;
    volatile unsigned period;
    void* volatile context;
    NfsCodePtr volatile callback;
};
static_assert(sizeof(SocketNotificationArguments) == 20);
static_assert(offsetof(SocketNotificationArguments, record) == 0);
static_assert(offsetof(SocketNotificationArguments, eventMask) == 4);
static_assert(offsetof(SocketNotificationArguments, period) == 8);
static_assert(offsetof(SocketNotificationArguments, context) == 12);
static_assert(offsetof(SocketNotificationArguments, callback) == 16);

unsigned SocketRecordPrefix::ConfigureNotifications(
    SocketRecordPrefix*, unsigned, unsigned, void*, NfsCodePtr) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "lea 4(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: [body] "i" (&ConfigureNotificationsBorrowed)
        : "eax", "ecx", "edx", "memory", "cc");
}

unsigned SocketRecordPrefix::ConfigureNotificationsBorrowed(
    SocketNotificationArguments* arguments) {
    auto* record = static_cast<volatile SocketRecordPrefix*>(arguments->record);
    const unsigned period = arguments->period;
    record->period = period;

    record = static_cast<volatile SocketRecordPrefix*>(arguments->record);
    const unsigned eventMask = arguments->eventMask;
    record->eventMask = eventMask;

    record = static_cast<volatile SocketRecordPrefix*>(arguments->record);
    void* const context = arguments->context;
    record->payload = reinterpret_cast<unsigned>(context);

    record = static_cast<volatile SocketRecordPrefix*>(arguments->record);
    const NfsCodePtr callback = arguments->callback;
    record->callback = callback;
    return 0u;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0084b560, nfs::net::SocketRecordPrefix::ConfigureNotifications);
NFS_DIAGNOSTIC_CODE(0x0084b560, nfs::net::SocketRecordPrefix::ConfigureNotifications);
