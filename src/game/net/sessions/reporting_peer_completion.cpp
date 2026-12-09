#include "game/net/sessions/reporting_peer_completion.h"
#include "game/net/sessions/reporting_peer_lifetime.h"
#include "game/net/sessions/reporting_session_roster.h"
#include "game/memory/byte_memory.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::net {
static_assert(offsetof(ReportingChannelStatus, requested) == 6);
int ReportConnectionStatus_864730(void*, int, int);

namespace {
using PeerWord = unsigned __attribute__((may_alias));
volatile PeerWord& Word(void* owner, unsigned offset) {
    return *reinterpret_cast<volatile PeerWord*>(reinterpret_cast<unsigned>(owner) + offset);
}
} // namespace

unsigned ReportingPeerCompletion::ReportResult(int code, ReportingChannelStatus* status,
                                              ReportingSessionState* session) {
    if (status->requested != 1u) return static_cast<unsigned>(code);
    void* const service = session->peer;
    const int reply = ReportConnectionStatus_864730(service, code, -1);
    Word(session, 0x170) = 1u;
    status->requested = 0;
    return static_cast<unsigned>(reply);
}

unsigned ReportingPeerCompletion::ReportResultEntry() {
    __asm__ volatile(
        "push %%edi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\tadd $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\tret"
        : : [body] "i"(&ReportingPeerCompletion::ReportResult) : "memory");
}

// Native 85C1A0 holds the incoming index before Retire's callbacks. Count is
// fresh both after those callbacks and after the overlapping compaction.
unsigned ReportingPeerLifetime::RemoveAndCompact(ReportingSessionState* session,
                                                 ReportingPeerLink* peer,
                                                 unsigned index) {
    Retire(session, peer);
    const unsigned count = Word(session, 0x190);
    if (index != count - 1u) {
        const unsigned bytes = (count - index - 1u) * 0xb0u;
        memory::Copy(peer,
            reinterpret_cast<const void*>(reinterpret_cast<unsigned>(peer) + 0xb0u), bytes);
    }
    const unsigned freshCount = Word(session, 0x190);
    const char* const name = reinterpret_cast<const char*>(
        reinterpret_cast<unsigned>(session) + 0x74u);
    Word(session, 0x190) = freshCount - 1u;
    const int indexOfSelf = ReportingSessionRoster::FindPeerByName(
        reinterpret_cast<ReportingSession*>(session), name);
    session->selfIndex = indexOfSelf;
    return static_cast<unsigned>(indexOfSelf);
}

unsigned ReportingPeerLifetime::RemoveAndCompactEntry(unsigned) {
    __asm__ volatile(
        "push 4(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\tadd $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\tret"
        : : [body] "i"(&ReportingPeerLifetime::RemoveAndCompact) : "memory");
}

} // namespace nfs::net

NFS_BIND_CODE(0x0085c070, nfs::net::ReportingPeerCompletion::ReportResultEntry);
NFS_DIAGNOSTIC_CODE(0x0085c070, nfs::net::ReportingPeerCompletion::ReportResultEntry);
NFS_BIND_CODE(0x0085c1a0, nfs::net::ReportingPeerLifetime::RemoveAndCompactEntry);
NFS_DIAGNOSTIC_CODE(0x0085c1a0, nfs::net::ReportingPeerLifetime::RemoveAndCompactEntry);
