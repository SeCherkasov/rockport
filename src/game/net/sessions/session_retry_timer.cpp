#include "game/net/sessions/session_request_queue.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::time {
unsigned TickCount();
}
namespace nfs::net {
namespace {
constexpr unsigned kRetryWindow = 30000;
constexpr unsigned kRetryLimit = 3;
using ScheduleCallback = void(void* owner, unsigned value, void* callback, void* context);
}  // namespace

unsigned SessionRequestQueue::OnRetryTimer(void*, unsigned value,
                                           SessionRequestQueue* session) {
    if (value != 0) {
        // The new value is visible to the clock call before the retry counter
        // is cleared. Its deadline addition wraps just like the native DWORD.
        session->unk_0020 = value;
        const unsigned deadline = ::nfs::time::TickCount() + kRetryWindow;
        session->unk_001c = deadline;
        session->unk_0024 = 0;
        return deadline;
    }

    const unsigned count = session->unk_0024 + 1u;
    session->unk_0024 = count;
    if (count == kRetryLimit) {
        session->unk_0024 = 0;
        return count;
    }
    const unsigned now = ::nfs::time::TickCount();
    session->unk_001c = now;
    return now;
}

void SessionRequestQueue::ScheduleRetry(SessionRequestQueue* session) {
    void* const owner = session->table;
    if (owner != nullptr) {
        const unsigned address = session->address;
        CodeAt<ScheduleCallback>(0x008447d0u)(owner, address,
            reinterpret_cast<void*>(&OnRetryTimer), session);
    }
}

}  // namespace nfs::net
NFS_BIND_CODE(0x00840410, nfs::net::SessionRequestQueue::OnRetryTimer);
NFS_DIAGNOSTIC_CODE(0x00840410, nfs::net::SessionRequestQueue::OnRetryTimer);
NFS_BIND_CODE(0x00840450, nfs::net::SessionRequestQueue::ScheduleRetry);
NFS_DIAGNOSTIC_CODE(0x00840450, nfs::net::SessionRequestQueue::ScheduleRetry);
