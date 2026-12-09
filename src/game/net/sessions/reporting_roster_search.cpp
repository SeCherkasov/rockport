#include "game/net/sessions/reporting_session_roster.h"
#include "core/hook.h"

namespace nfs::net {
namespace {
using Byte = unsigned char __attribute__((may_alias));
unsigned ReadByte(unsigned address) {
    return *reinterpret_cast<const volatile Byte*>(address);
}
static_assert(8 + offsetof(ReportingSessionPeer, identity) +
              offsetof(ReportingPeerRecord, name) == 0x50);
} // namespace

ReportingPeerTablePrefix* ReportingSessionRoster::LocateTable(const void*) {
    asm volatile("mov 4(%%esp), %%eax\n\tadd %0, %%eax\n\tret"
                 :: "i"(offsetof(ReportingSession, peerCount)) : "eax", "cc");
}

// 85BDA0 holds the initial signed count, but reloads the actual name home
// before comparing every candidate. No bound is imposed on either string.
int ReportingSessionRoster::FindIncoming(const ReportingPeerTablePrefix* table,
                                          const volatile unsigned* actual) {
    const int count = table->count;
    unsigned entry = reinterpret_cast<unsigned>(table) + 0x50u;
    for (int index = 0; index < count; ++index, entry += 0xb0u) {
        unsigned left = entry;
        unsigned right = actual[0];
        for (;;) {
            const unsigned first = ReadByte(left);
            if (first != ReadByte(right)) break;
            if (first == 0) return index;
            const unsigned second = ReadByte(left + 1u);
            if (second != ReadByte(right + 1u)) break;
            if (second == 0) return index;
            left += 2u;
            right += 2u;
        }
    }
    return -1;
}

// Typed clients pass the session and name; both fronts borrow the name home.
int ReportingSessionRoster::FindPeerByName(ReportingSession*, const char*) {
    asm volatile("mov 4(%%esp),%%eax\n\tadd $0x190,%%eax\n\t"
                 "lea 8(%%esp),%%edx\n\tpush %%edx\n\tpush %%eax\n\t"
                 "call %c[body]\n\tadd $8,%%esp\n\tret"
        : : [body] "i"(&ReportingSessionRoster::FindIncoming) : "memory");
}

int ReportingSessionRoster::FindPeerByNameEntry(const char*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t"
                 "call %c[body]\n\tadd $8,%%esp\n\tret"
        : : [body] "i"(&ReportingSessionRoster::FindIncoming) : "memory");
}
} // namespace nfs::net

NFS_BIND_CODE(0x0085bda0, nfs::net::ReportingSessionRoster::FindPeerByNameEntry);
NFS_DIAGNOSTIC_CODE(0x0085bda0, nfs::net::ReportingSessionRoster::FindPeerByNameEntry);

NFS_BIND_CODE(0x0085ce00, nfs::net::ReportingSessionRoster::LocateTable);
NFS_DIAGNOSTIC_CODE(0x0085ce00, nfs::net::ReportingSessionRoster::LocateTable);
