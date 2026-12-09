#include "game/time/clock.h"
#include "game/net/transport/session_lock.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
int PollSockets_8505e0(unsigned now);
}  // namespace nfs::net
namespace nfs::time {
unsigned TickCount();
}  // namespace nfs::time



// OnTimer, EA library unit 26.

namespace nfs::net {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x00850CE0, 81 bytes. Timer callback registered by 0x00850EC0 and
// 0x00851080 (pushed at 0x00850FE5/0x008510BF). When the lock at
// 0x009C3CD8 is taken (0x0084BD10) the pump 0x008505E0 runs with the
// current tick count (0x0084BCB0) while it answers > 0, the miss count at
// 0x009C3880 is cleared and the lock released (0x0084BDF0); when it is
// busy the miss count is incremented. cdecl, `ret`; answers 0.
using Pump850ce0Fn = int(unsigned now);

int OnTimer_850ce0() {
    void* const lock = reinterpret_cast<void*>(NFS_AT(bss_009C3CD8));
    if (::nfs::net::SessionLock::TryAcquire(lock) == 0) {
        Global<int>(NFS_AT(bss_009C3880)) += 1;
        return 0;
    }
    const unsigned now = ::nfs::time::TickCount();
    while (::nfs::Named<Pump850ce0Fn>(&::nfs::net::PollSockets_8505e0)(now) > 0) {
    }
    Global<int>(NFS_AT(bss_009C3880)) = 0;
    ::nfs::net::SessionLock::Release(lock);
    return 0;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00850ce0, nfs::net::OnTimer_850ce0);
NFS_DIAGNOSTIC_CODE(0x00850ce0, nfs::net::OnTimer_850ce0);
