#include "game/time/clock.h"
#include "game/net/transport/session_lock.h"
#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
int NFS_THISCALL PumpConnection_84e1c0(void* self);
}  // namespace nfs::net
namespace nfs::time {
unsigned TickCount();
}  // namespace nfs::time



// The socket callback of a connection (kAcceptor in net/connectionpump.cpp
// and net/listenstart.cpp): one pump of PumpConnection_84e1c0 under the
// connection's own lock record at +0x1EC. Belongs next to
// net/connectionpump.cpp.

namespace nfs::net {

// 0x0084BD10, try-enter of a lock record (net/lockenter.cpp): cdecl, one
// word, nonzero when the lock was taken.

// 0x0084BCB0, TickCount (time/tick.cpp): no arguments.

// 0x0084E1C0, PumpConnection_84e1c0: thiscall, no stack words.
using Pump84e570Fn = int NFS_THISCALL(void* connection);

// 0x0084BDF0, release of a lock record (net/fieldat8cc.cpp): cdecl, one
// word.

// 0x0084E570, 55 bytes. Cdecl, three words -- the socket record, an event
// word and the connection (net/socket.cpp calls it with +0x80 of the
// session, 0 and the session); only the third is read. When the lock at
// +0x1EC is taken (0x0084BD10), the tick count is fetched (0x0084BCB0; the
// original parks it in the dead third-argument slot and never reads it),
// the connection is pumped once (0x0084E1C0, answer dropped) and the lock
// released (0x0084BDF0). Answers 0 either way. Bare `ret`.
//
// The tick is stored into the slot all the same (0x0084E590): the slot is
// the caller's memory, and a store the original makes there is kept
// rather than argued dead.
int PumpLocked_84e570(void* socket, int event, void* connection) {
    static_cast<void>(socket);
    static_cast<void>(event);
    void* const self = connection;
    void* const lock = static_cast<unsigned char*>(self) + 0x1ec;
    if (::nfs::net::SessionLock::TryAcquire(lock) != 0) {
        *reinterpret_cast<volatile unsigned*>(&connection) =
            ::nfs::time::TickCount();
        ::nfs::Named<Pump84e570Fn>(&::nfs::net::PumpConnection_84e1c0)(self);
        ::nfs::net::SessionLock::Release(lock);
    }
    return 0;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0084e570, nfs::net::PumpLocked_84e570);
NFS_DIAGNOSTIC_CODE(0x0084e570, nfs::net::PumpLocked_84e570);
