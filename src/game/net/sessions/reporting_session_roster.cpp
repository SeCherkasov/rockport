#include "game/net/sessions/reporting_session_roster.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"

namespace nfs::net {
int FormatBoundedText_846010(char*, unsigned, const char*, ...);

namespace {
using RosterWord = unsigned __attribute__((may_alias));
using RosterHalf = unsigned short __attribute__((may_alias));

volatile RosterWord& Word(void* base, unsigned offset) {
    return *reinterpret_cast<volatile RosterWord*>(reinterpret_cast<unsigned>(base) + offset);
}
volatile RosterHalf& Half(void* base, unsigned offset) {
    return *reinterpret_cast<volatile RosterHalf*>(reinterpret_cast<unsigned>(base) + offset);
}
} // namespace

// 85BBB0: source is captured before clearing the slot, but the actual session
// word is read after that clear. The endpoint text aliases identity.name's tail.
int ReportingSessionRoster::InitializeIncoming(ReportingSessionPeer* peer,
                                                const volatile unsigned* actual) {
    const auto* const source = reinterpret_cast<const ReportingPeerRecord*>(actual[1]);
    FillWords(peer, 0u, 0x2cu);
    auto* const session = reinterpret_cast<ReportingSession*>(actual[0]);
    CopyWords(peer, source, 0x22u);
    Word(peer, 0xa8) = 0xffffffffu;
    const unsigned short sessionWord = Half(session, 0x28);
    const unsigned second = Word(peer, 4);
    Half(peer, 0x8c) = sessionWord;
    const unsigned first = Word(peer, 0);
    Half(peer, 0x94) = 0x1770u;
    return FormatBoundedText_846010(peer->EndpointText(), 0x20u,
        reinterpret_cast<const char*>(NFS_AT(rdata_008C7AAC)), first, second);
}

int ReportingSessionRoster::InitializePeer(ReportingSession*, const ReportingPeerRecord*) {
    __asm__ volatile(
        "lea 4(%%esp),%%eax\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
        : : [body] "i"(&ReportingSessionRoster::InitializeIncoming) : "memory");
}

// Keep the two initializer words pending through RefreshAddresses, as in
// 85CCD7..85CCF8. This boundary also carries its physical EAX without casting a
// void provider to a different C++ prototype. RefreshAddresses' native cookie
// frame/reply remains its existing explicit 5.11.4 boundary.
unsigned ReportingSessionRoster::InitializeAndRefresh(ReportingSession*,
                                                       const ReportingPeerRecord*,
                                                       ReportingSessionPeer*) {
    __asm__ volatile(
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%esi,-8\n\t"
        "mov 8(%%esp),%%esi\n\t"
        "mov 16(%%esp),%%edx\n\t"
        "push 12(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[initialize]\n\t"
        "mov 0x190(%%esi),%%edx\n\tinc %%edx\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "mov %%edx,0x190(%%esi)\n\t"
        "call %c[refresh]\n\t"
        "add $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\t"
        "pop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore %%esi\n\tret"
        : : [initialize] "i"(&ReportingSessionRoster::InitializePeer),
            [refresh] "i"(&ReportingSession::RefreshAddresses) : "memory");
}

// 85CCB0: capacity is an equality gate, not a signed clamp. The source actual
// word is only borrowed after both gates; the owner stays held across callbacks.
unsigned ReportingSessionRoster::AppendIncoming(const volatile unsigned* actual) {
    auto* const session = reinterpret_cast<ReportingSession*>(actual[0]);
    if (Word(session, 0x18c) == 0u) return 0u;
    const unsigned count = Word(session, 0x190);
    if (count == Word(session, 0x194)) return count;
    const auto* const record = reinterpret_cast<const ReportingPeerRecord*>(actual[1]);
    auto* const peer = reinterpret_cast<ReportingSessionPeer*>(
        reinterpret_cast<unsigned>(session) + 0x198u + count * 0xb0u);
    return InitializeAndRefresh(session, record, peer);
}

unsigned ReportingSessionRoster::Append(ReportingSession*, const ReportingPeerRecord*) {
    __asm__ volatile(
        "lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&ReportingSessionRoster::AppendIncoming) : "memory");
}

} // namespace nfs::net

NFS_BIND_CODE(0x0085bbb0, nfs::net::ReportingSessionRoster::InitializePeer);
NFS_DIAGNOSTIC_CODE(0x0085bbb0, nfs::net::ReportingSessionRoster::InitializePeer);
NFS_BIND_CODE(0x0085ccb0, nfs::net::ReportingSessionRoster::Append);
NFS_DIAGNOSTIC_CODE(0x0085ccb0, nfs::net::ReportingSessionRoster::Append);
