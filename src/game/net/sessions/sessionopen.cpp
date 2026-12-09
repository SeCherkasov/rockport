#include "game/net/sessions/session_once_subscription.h"
#include "game/net/sessions/session_request_queue.h"
#include "game/string/byte_string.h"
#include "core/hook.h"
#include "core/original.h"

// Opening a session: timeouts, the connection counters, an optional first
// request and the name, then the `init` state.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x00841220, 149 bytes. The timeout at +0x2C is the one given, at least
// 5000; +0x183C is cleared and the retry period stored at +0x1838 and
// +0x1840. After the reset (0x008401F0, session in eax) +0x1898, +0x1C and
// +0x24 are cleared and +0x20 set to -1. With a request given it is queued
// (0x00841010, kind 3), and a negative answer is returned at once. Otherwise
// the name is copied into the 64 bytes at +0x20B8 (0x007C64E0) with the last
// one zeroed, the state at +0x08 becomes `init`, and the answer is the
// request's (0 without one). Cdecl, six stack words, bare `ret`.
int Open_841220(void* session, const char* name, int period, void* request,
                void* extra, unsigned timeout) {
    if (timeout < 0x1388u) {
        timeout = 0x1388u;
    }
    At<unsigned>(session, 0x2c) = timeout;
    At<unsigned>(session, 0x183c) = 0;
    At<int>(session, 0x1838) = period;
    At<int>(session, 0x1840) = period;
    SessionRequestQueue::Drain(session);
    At<unsigned>(session, 0x1898) = 0;
    At<unsigned>(session, 0x1c) = 0;
    At<int>(session, 0x20) = -1;
    At<unsigned>(session, 0x24) = 0;
    int answer = 0;
    if (request != nullptr) {
        answer = SessionOnceSubscription::Create(
            static_cast<SessionRequestQueue*>(session), 3u,
            reinterpret_cast<unsigned>(request), reinterpret_cast<unsigned>(extra));
        if (answer < 0) {
            return answer;
        }
    }
    ::nfs::str::bytes::CopyPadded(
        static_cast<char*>(session) + 0x20b8, name, 0x40);
    At<char>(session, 0x20f7) = 0;
    At<unsigned>(session, 0x8) = 0x696e6974u;
    return answer;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00841220, nfs::net::Open_841220);
NFS_DIAGNOSTIC_CODE(0x00841220, nfs::net::Open_841220);
