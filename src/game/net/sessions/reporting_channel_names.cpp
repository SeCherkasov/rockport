#include "game/net/sessions/reporting_sessions.h"
#include "game/net/sessions/reporting_session_state.h"
#include "core/hook.h"
#include "game/net/original_data/objects.h"

namespace nfs::net {
int FormatBoundedText_846010(char*, unsigned, const char*, ...);

namespace {
using Word = unsigned __attribute__((may_alias));
using Byte = unsigned char __attribute__((may_alias));
unsigned ReadWord(unsigned address) {
    return *reinterpret_cast<const volatile Word*>(address);
}
unsigned ReadByte(unsigned address) {
    return *reinterpret_cast<const volatile Byte*>(address);
}
// Only the sign of the native unsigned-byte comparison is consumed. Keep
// the two-byte walk and its load/NUL order, without adding string bounds.
bool Before(unsigned left, unsigned right) {
    for (;;) {
        const unsigned first = ReadByte(left);
        const unsigned otherFirst = ReadByte(right);
        if (first != otherFirst) return first < otherFirst;
        if (first == 0) return false;
        const unsigned second = ReadByte(left + 1u);
        const unsigned otherSecond = ReadByte(right + 1u);
        if (second != otherSecond) return second < otherSecond;
        if (second == 0) return false;
        left += 2u;
        right += 2u;
    }
}
static_assert(sizeof(ReportingPeerLink) == 0xb0);
static_assert(offsetof(ReportingPeerLink, name) + 0x20 == 0x68);
static_assert(offsetof(ReportingSessionState, links) +
              offsetof(ReportingPeerLink, name) + 0x20 == 0x200);

int FormatPeerChannelName(const ReportingSessionState& session,
                          const ReportingPeerLink& peer, bool ownFirst,
                          char* destination, unsigned capacity,
                          const char* kind, unsigned nonce) {
    const char* const first = ownFirst ? session.name : peer.name;
    const char* const second = ownFirst ? peer.name : session.name;
    const int result = FormatBoundedText_846010(destination, capacity,
        reinterpret_cast<const char*>(NFS_AT(rdata_008C7ACC)), first, second,
        kind, nonce);
    destination[capacity - 1u] = 0;
    return result;
}
} // namespace

int ReportingSessions::BuildPeerChannelName(const ReportingSessionState& session,
        const ReportingPeerLink& peer, char* destination, unsigned capacity,
        int index, const char* kind) {
    const bool ownFirst = session.selfIndex < index;
    const unsigned nonce = session.nonce;
    return FormatPeerChannelName(session, peer, ownFirst, destination, capacity, kind, nonce);
}

int ReportingSessions::BuildPeerChannelNameIncoming(const volatile unsigned* actual,
        unsigned capacity, char* destination, const ReportingSessionState* session,
        const ReportingPeerLink* peer) {
    const int ownIndex = session->selfIndex;
    const bool ownFirst = ownIndex < static_cast<int>(actual[0]);
    const unsigned nonce = session->nonce;
    const auto* const kind = reinterpret_cast<const char*>(actual[1]);
    return FormatPeerChannelName(*session, *peer, ownFirst, destination, capacity, kind, nonce);
}

int ReportingSessions::BuildPeerChannelNameEntry(int, const char*) {
    asm volatile(
        "push %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%edi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "lea 20(%%esp),%%edx\n\tpush %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\tadd $20,%%esp\n\t.cfi_adjust_cfa_offset -20\n\tret"
        : : [body] "i"(&BuildPeerChannelNameIncoming) : "memory");
}

unsigned ReportingSessions::BuildPairNameIncoming(ReportingSessionState* session,
                                                  const volatile unsigned* actual) {
    const unsigned index = static_cast<unsigned>(session->selfIndex);
    const unsigned offset = index * 0xb0u;
    const unsigned peer = actual[0];
    const unsigned base = reinterpret_cast<unsigned>(session);
    const unsigned own = base + offset + 0x200u;
    const unsigned orderByName = ReadWord(base + 0x178u);
    const unsigned other = peer + 0x68u;
    const bool ownLeads = orderByName != 0
        ? Before(other, own) : ReadWord(base + 0x18cu) == 1u;
    const unsigned code = ownLeads ? 0x101u : 0x102u;
    const char* const first = reinterpret_cast<const char*>(ownLeads ? own : other);
    const char* const second = reinterpret_cast<const char*>(ownLeads ? other : own);
    // Native reads capacity before destination, after the endpoint comparison.
    const unsigned capacity = actual[2];
    char* const destination = reinterpret_cast<char*>(actual[1]);
    FormatBoundedText_846010(destination, capacity,
        reinterpret_cast<const char*>(NFS_AT(rdata_008C7AB8)), first, second);
    return code;
}

unsigned ReportingSessions::BuildPairChannelName(ReportingSessionState* session,
                                                 ReportingPeerLink* peer,
                                                 char* destination, unsigned capacity) {
    const volatile unsigned actual[3] = {reinterpret_cast<unsigned>(peer),
        reinterpret_cast<unsigned>(destination), capacity};
    return BuildPairNameIncoming(session, actual);
}

unsigned ReportingSessions::BuildPairChannelNameEntry(ReportingPeerLink*, char*, unsigned) {
    asm volatile("lea 4(%%esp),%%edx\n\tpush %%edx\n\tpush %%eax\n\t"
                 "call %c[body]\n\tadd $8,%%esp\n\tret"
        : : [body] "i"(&ReportingSessions::BuildPairNameIncoming) : "memory");
}
} // namespace nfs::net

NFS_BIND_CODE(0x0085bfa0, nfs::net::ReportingSessions::BuildPairChannelNameEntry);
NFS_DIAGNOSTIC_CODE(0x0085bfa0, nfs::net::ReportingSessions::BuildPairChannelNameEntry);
NFS_BIND_CODE(0x0085c6e0, nfs::net::ReportingSessions::BuildPeerChannelNameEntry);
NFS_DIAGNOSTIC_CODE(0x0085c6e0, nfs::net::ReportingSessions::BuildPeerChannelNameEntry);
