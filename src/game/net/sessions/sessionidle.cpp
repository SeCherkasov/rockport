#include "game/net/sessions/session_channel_slots.h"
#include "game/runtime/diagnostics/stack_cookie.h"
#include "game/net/sessions/session_request_queue.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
int FormatLine_83c9b0(char* buffer, int room, const char* format, ...);
}  // namespace nfs::net
namespace nfs::sweep49 {
void Release_8443d0(void* table);
}  // namespace nfs::sweep49



// Put a lobby session back to idle: the status lines are formatted, a
// pending 'sele' request in one of four states is stamped, the table at
// +0x4 is released and the counters are reset.

namespace nfs::net {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x0083C9B0 -- a bounded printf, cdecl (buffer, room, format, ...).
using SessionIdle8412e0FormatFn = int(char* buffer, int room,
                                      const char* format, ...);
// 0x008443D0 -- release a table, cdecl.
using SessionIdle8412e0ReleaseFn = void(void* table);
// 0x007D6CB0: the /GS cookie check, the saved word in ecx.

}  // namespace

// 0x008412E0, 280 bytes. (session) on the stack; cdecl, bare `ret`, the
// one caller 0x0079D750 never reads eax.
//
// 0x008412FA: a session already idle (+0xC == 1) is left alone.
// 0x00841304..0x00841351: the status line into a 0x100-byte buffer (with
//   the words 1, 1, 0x02010080 and seven zeros), then "~USERSET%d=" for
//   0..3 into the same buffer.
// 0x00841353..0x0084139B: in the states 'idle', 'auth', 'acct' and 'skey'
//   a pending 'sele' request is stamped with the buffer and its first word.
// 0x0084139E..0x008413DD: the table at +0x4 released and cleared, 0x008449B0
//   when +0x1834 is set, then +0x1C = 0, +0x20 = -1, +0x24 = 0, +0xC = 1.
void Idle_8412e0(unsigned char* session) {
    const unsigned cookie = runtime::StackCookie::Capture();
    if (At<int>(session, 0xc) != 1) {
        char buffer[0x100];
        ::nfs::Named<SessionIdle8412e0FormatFn>(&::nfs::net::FormatLine_83c9b0)(
            buffer, 0x100, reinterpret_cast<const char*>(NFS_AT(rdata_008C68E8)), 1, 1,
            0x02010080, 0, 0, 0, 0, 0, 0, 0);
        for (int index = 0; index < 4; ++index) {
            ::nfs::Named<SessionIdle8412e0FormatFn>(&::nfs::net::FormatLine_83c9b0)(
                buffer, 0x100, reinterpret_cast<const char*>(NFS_AT(rdata_008C68D8)),
                index);
        }
        const unsigned state = At<unsigned>(session, 0x8);
        if (state == 0x69646c65u || state == 0x61757468u ||
            state == 0x61636374u || state == 0x736b6579u) {
            if (unsigned* const request = SessionRequestQueue::Enqueue(
                    session, 0x73656c65u, 0, 0)) {
                SessionRequestQueue::StampAndSend(
                    reinterpret_cast<SessionRequestQueue*>(session),
                    0x73656c65u, buffer, *request);
            }
        }
        if (void* const table = At<void*>(session, 0x4)) {
            ::nfs::Named<SessionIdle8412e0ReleaseFn>(&::nfs::sweep49::Release_8443d0)(table);
            At<void*>(session, 0x4) = nullptr;
        }
        if (At<int>(session, 0x1834) != 0) {
            ::nfs::net::SessionChannelSlots::Destroy(session);
        }
        At<int>(session, 0x1c) = 0;
        At<int>(session, 0x20) = -1;
        At<int>(session, 0x24) = 0;
        At<int>(session, 0xc) = 1;
    }
    runtime::StackCookie::Check(cookie);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x008412e0, nfs::net::Idle_8412e0);
NFS_DIAGNOSTIC_CODE(0x008412e0, nfs::net::Idle_8412e0);
