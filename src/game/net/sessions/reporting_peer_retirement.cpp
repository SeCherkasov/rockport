#include "game/net/sessions/reporting_sessions.h"
#include "game/net/sessions/reporting_peer_lifetime.h"
#include "game/net/sessions/reporting_session_roster.h"
#include "game/net/legacy/reportingserviceprefix.h"
#include "game/memory/byte_memory.h"
#include "core/hook.h"
#include "core/preserve.h"

// Clear the published peer table or compact only entries marked for release.
// Release, name lookup and overlapping copy keep their existing profiles.
namespace nfs::net {
namespace {

inline void* FillDwords(void* dst, unsigned value, unsigned count) {
    __asm__ volatile("rep stosl"
                     : "+D"(dst), "+c"(count)
                     : "a"(value)
                     : "memory");
    return dst;
}

constexpr unsigned kEntries = 0x198;
constexpr unsigned kEntryStride = 0xb0;

}  // namespace

// 0x0085CD80. cdecl, one stack argument, plain `ret`.
void ReportingSessions::ClearPeers(void* self) {
    if (static_cast<ReportingServicePrefix*>(self)->field_18c == 0) {
        return;
    }

    if (static_cast<ReportingServicePrefix*>(self)->field_190 > 0) {
        int index = 0;
        do {
            if (index != static_cast<ReportingServicePrefix*>(self)->field_d4) {
                ReportingPeerLifetime::Retire(
                    static_cast<ReportingSessionState*>(self),
                    reinterpret_cast<ReportingPeerLink*>(
                        static_cast<unsigned char*>(self) + kEntries +
                        static_cast<unsigned>(index) * kEntryStride));
            }
            ++index;
        } while (index < static_cast<ReportingServicePrefix*>(self)->field_190);
    }

    static_cast<ReportingServicePrefix*>(self)->field_190 = 0;
    FillDwords(static_cast<ReportingServicePrefix*>(self)->field_198, 0,
               kEntryStride / 4);
    static_cast<ReportingServicePrefix*>(self)->field_184 = 0;
    static_cast<ReportingServicePrefix*>(self)->field_188 = 0;
    static_cast<ReportingServicePrefix*>(self)->field_18c = 0;
}

}  // namespace nfs::net

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// 0x007C4840, memmove: cdecl, three words.

// 0x0085C950, 173 bytes. Walks the entries while the index is below the
// count (re-read each step); one whose byte +0xAE has bit 0 is released
// (0x0085C120), the entries after it (count - index - 1, when it is not
// the last) moved down one place by memmove, the count dropped by one and
// +0xD4 set to the index 0x0085BDA0 finds for the name at +0x74; the walk
// then looks at the same index again. cdecl, no stack words, bare `ret`,
// the session taken in ebx (`mov eax,[ebx+0x190]` at 0x0085C951). It
// leaves the count in eax, which 0x0085CD00 hands on as its own answer.
}  // namespace

int ReportingSessions::SweepMarkedPeers(void* session) {
    int& count = At<int>(session, 0x190);
    if (count <= 0) {
        return count;
    }
    unsigned char* const base = static_cast<unsigned char*>(session);
    unsigned char* entry = base + 0x198;
    unsigned char* next = base + 0x248;
    int index = 0;
    do {
        if ((entry[0xae] & 1) != 0) {
            ReportingPeerLifetime::Retire(static_cast<ReportingSessionState*>(session),
                                         reinterpret_cast<ReportingPeerLink*>(entry));
            const int held = count;
            if (index != held - 1) {
                ::nfs::memory::Copy(
                    entry, next, static_cast<unsigned>(held - index - 1) *
                                     0xb0u);
            }
            --count;
            At<int>(session, 0xd4) = ReportingSessionRoster::FindPeerByName(
                static_cast<ReportingSession*>(session), &At<char>(session, 0x74));
            --index;
            entry -= 0xb0;
            next -= 0xb0;
        }
        ++index;
        entry += 0xb0;
        next += 0xb0;
    } while (index < count);
    return count;
}

// Original EBX-only boundary; typed clients bypass this bridge.
NFS_TAKE_EBX_CDECL_R(0, int, SweepReportingEntriesNative, (), ReportingSessions::SweepMarkedPeers)

}  // namespace nfs::net

NFS_BIND_CODE(0x0085cd80, nfs::net::ReportingSessions::ClearPeers);
NFS_DIAGNOSTIC_CODE(0x0085cd80, nfs::net::ReportingSessions::ClearPeers);
NFS_BIND_CODE(0x0085c950, nfs::net::SweepReportingEntriesNative);
NFS_DIAGNOSTIC_CODE(0x0085c950, nfs::net::SweepReportingEntriesNative);

// Select a requested peer, mark it, then compact only outside notification.
namespace nfs::net {
// 0x0085CD00, 98 bytes. The session, a name and an index, cdecl, bare
// `ret`. With a name the index is the one 0x0085BDA0 finds (a negative one
// is the answer). Index 0 goes on only while +0x178 is set; the session's
// own index (+0xD4) never. The entry's flag byte (+0x246 of the 0xB0-byte
// entry from +0x198) gets bit 0, and unless a notice runs (+0x17C, which
// is then the answer) the entries are swept (0x0085C950) and its count is
// the answer. No caller reads it.
int ReportingSessions::DropPeer(unsigned char* session, const char* name, int index) {
    int chosen;
    if (name != nullptr) {
        chosen = ReportingSessionRoster::FindPeerByName(
            reinterpret_cast<ReportingSession*>(session), name);
        if (chosen < 0) {
            return chosen;
        }
    } else {
        chosen = index;
    }
    if (chosen == 0 && At<int>(session, 0x178) == 0) {
        return 0;
    }
    if (chosen == At<int>(session, 0xd4)) {
        return chosen;
    }
    At<unsigned char>(session, chosen * 0xb0 + 0x246) |= 1;
    const int busy = At<int>(session, 0x17c);
    if (busy != 0) {
        return busy;
    }
    return ReportingSessions::SweepMarkedPeers(session);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0085cd00, nfs::net::ReportingSessions::DropPeer);
NFS_DIAGNOSTIC_CODE(0x0085cd00, nfs::net::ReportingSessions::DropPeer);
