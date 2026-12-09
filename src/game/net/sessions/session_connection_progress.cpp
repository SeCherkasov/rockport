#include "game/net/platform/network_clock.h"
#include "game/net/sessions/session_request_queue.h"
#include "core/hook.h"
#include "core/original.h"
#include <bit>

namespace nfs::net {
int OpenQuery_852440(void* object, const char* name, unsigned address, unsigned port);
int Query_8519e0(void* record, unsigned tag);
int Reset_851aa0(void* record);
int SetSecure_851bd0(void* record, int mode);

namespace {
constexpr unsigned kOffline = 0x6f66666c;
constexpr unsigned kRedirecting = 0x72646972;
constexpr unsigned kTimeout = 0x74696d65;
constexpr unsigned kEncryptionQuery = 0x63727970;

void* CurrentEndpoint(SessionRequestQueue* session) {
    return reinterpret_cast<void*>(session->endpoint);
}

// Construction owns a larger allocation than the borrowed queue prefix.
// Only this port DWORD and the name start are used by the restart contract.
struct __attribute__((packed, may_alias)) ConnectionPort {
    volatile unsigned value;
};
unsigned ReadConnectionPort(SessionRequestQueue* session) {
    auto* const port = reinterpret_cast<ConnectionPort*>(
        reinterpret_cast<unsigned char*>(session) + 0x1840);
    return port->value;
}
const char* ConnectionName(SessionRequestQueue* session) {
    return reinterpret_cast<const char*>(session) + 0x20b8;
}

void OpenConnectionQuery(SessionRequestQueue* session, const char* name,
                         unsigned portAdjustment) {
    const unsigned port = ReadConnectionPort(session) + portAdjustment;
    void* const endpoint = CurrentEndpoint(session);
    (void)OpenQuery_852440(endpoint, name, 0, port);
}

void RestartEndpointQuery(SessionRequestQueue* session) {
    const char* const storedName = ConnectionName(session);
    const bool secure = *reinterpret_cast<const volatile unsigned char*>(storedName) == '*';
    const char* const queryName = storedName + (secure ? 1 : 0);
    (void)Reset_851aa0(CurrentEndpoint(session));

    if (secure && Query_8519e0(CurrentEndpoint(session), kEncryptionQuery) == 0) {
        OpenConnectionQuery(session, queryName, 1);
        (void)SetSecure_851bd0(CurrentEndpoint(session), 1);
    } else {
        OpenConnectionQuery(session, queryName, 0);
    }
}

int ClockGap(unsigned later, unsigned earlier) {
    return std::bit_cast<int>(later - earlier);
}

void CompensateClockPause(SessionRequestQueue* session, unsigned now) {
    const unsigned lastRun = session->deadlineLastRun;
    if (lastRun != 0) {
        const unsigned gap = now - lastRun;
        if (std::bit_cast<int>(gap) > 5000) {
            session->connectionDeadline = session->connectionDeadline + gap;
        }
    }
}

void NotifyExpiredLimits(SessionRequestQueue* session, unsigned now) {
    const unsigned deadline = session->connectionDeadline;
    if (ClockGap(deadline, now) < 0) {
        (void)SessionRequestQueue::Reset(session, kTimeout, 0);
    }

    // The first Reset may change all of these fields. Native reads the tick
    // before the allowance, and retains that pair for the signed comparison.
    if (session->count != 0) {
        const unsigned peerTick = session->records[0].tick;
        const unsigned allowance = session->unk_0034;
        if (ClockGap(now, peerTick) > std::bit_cast<int>(allowance)) {
            (void)SessionRequestQueue::Reset(session, kTimeout, 0);
        }
    }
}
}  // namespace

unsigned SessionRequestQueue::RestartConnection(SessionRequestQueue* session) {
    RestartEndpointQuery(session);
    void* const endpoint = CurrentEndpoint(session);
    session->connectionState = kRedirecting;
    const unsigned now = ReadEndpointClock(endpoint);
    const unsigned allowance = session->unk_002c;
    const unsigned deadline = now + allowance;
    session->connectionDeadline = deadline;
    session->deadlineLastRun = 0;
    return deadline;
}

void SessionRequestQueue::CheckConnectionDeadlines(SessionRequestQueue* session, unsigned now) {
    if (session->connectionState == kOffline) return;
    CompensateClockPause(session, now);
    NotifyExpiredLimits(session, now);
    session->deadlineLastRun = now;
}

unsigned SessionRequestQueue::RestartConnectionNative() {
    asm volatile("push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: [body] "i" (&SessionRequestQueue::RestartConnection) : "memory", "cc");
}
void SessionRequestQueue::CheckConnectionDeadlinesNative() {
    asm volatile("push %%edi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
        :: [body] "i" (&SessionRequestQueue::CheckConnectionDeadlines) : "memory", "cc");
}
}  // namespace nfs::net
NFS_BIND_CODE(0x00840480, nfs::net::SessionRequestQueue::RestartConnectionNative);
NFS_DIAGNOSTIC_CODE(0x00840480, nfs::net::SessionRequestQueue::RestartConnectionNative);
NFS_BIND_CODE(0x00841510, nfs::net::SessionRequestQueue::CheckConnectionDeadlinesNative);
NFS_DIAGNOSTIC_CODE(0x00841510, nfs::net::SessionRequestQueue::CheckConnectionDeadlinesNative);
