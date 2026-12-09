#include "game/net/sessions/reporting_session.h"
#include "core/hook.h"
#include <bit>

namespace nfs::net {
int ReportingSession::OpenIncoming(const volatile unsigned* input, unsigned nextState) {
    auto* const self = reinterpret_cast<ReportingSession*>(input[0]);
    auto* const live = static_cast<volatile ReportingSession*>(self);
    const unsigned currentState = live->state;
    if (currentState != 0) return std::bit_cast<int>(currentState);
    // Capture all actual words before the possibly aliased mode store.
    const int count = static_cast<int>(input[2]);
    auto* const records = reinterpret_cast<const ReportingPeerRecord*>(input[1]);
    const unsigned mode = input[3];
    live->mode = mode;
    PreparePeers(self, records, count);
    const int reply = RefreshAddresses(self);
    live->state = nextState;
    return reply;
}

// Each cdecl4 entry returns the prior state or the full address refresh reply.
#define REPORTING_OPEN_ENTRY(Name, State) \
int ReportingSession::Name(ReportingSession*, const ReportingPeerRecord*, int, unsigned) { \
    asm volatile("lea 4(%%esp),%%eax\n\tpush $" #State "\n\t.cfi_adjust_cfa_offset 4\n\t" \
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %c[body]\n\t" \
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret" \
        : : [body] "i"(&OpenIncoming) : "memory"); \
}
REPORTING_OPEN_ENTRY(OpenLocal, 1)
REPORTING_OPEN_ENTRY(OpenLocalAlternate, 1)
REPORTING_OPEN_ENTRY(OpenPaired, 2)
REPORTING_OPEN_ENTRY(OpenPairedAlternate, 2)
#undef REPORTING_OPEN_ENTRY
} // namespace nfs::net
NFS_BIND_CODE(0x0085cbb0, nfs::net::ReportingSession::OpenLocal);
NFS_DIAGNOSTIC_CODE(0x0085cbb0, nfs::net::ReportingSession::OpenLocal);
NFS_BIND_CODE(0x0085cbf0, nfs::net::ReportingSession::OpenLocalAlternate);
NFS_DIAGNOSTIC_CODE(0x0085cbf0, nfs::net::ReportingSession::OpenLocalAlternate);
NFS_BIND_CODE(0x0085cc30, nfs::net::ReportingSession::OpenPaired);
NFS_DIAGNOSTIC_CODE(0x0085cc30, nfs::net::ReportingSession::OpenPaired);
NFS_BIND_CODE(0x0085cc70, nfs::net::ReportingSession::OpenPairedAlternate);
NFS_DIAGNOSTIC_CODE(0x0085cc70, nfs::net::ReportingSession::OpenPairedAlternate);
