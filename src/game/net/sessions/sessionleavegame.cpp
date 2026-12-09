#include "game/net/parameters/parameter_text_editor.h"
#include "game/runtime/diagnostics/stack_cookie.h"
#include "game/net/sessions/session_channel_slots.h"
#include "game/net/sessions/session_request_queue.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
}  // namespace nfs::net
namespace nfs::sweep49 {
void* Create_844340(int slots);
}  // namespace nfs::sweep49



// Leave the game a lobby session is in: fresh slot tables, "INGAME=0" and,
// in one of four states, a pending 'sele' request stamped with it.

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

// 0x00844340 -- a table of a number of slots, cdecl.
using LeaveGame841400CreateFn = void*(int slots);
// 0x0083A980 -- put NAME=value into a text, cdecl (text, capacity, name,
// value).
// 0x007D6CB0: the /GS cookie check, the saved word in ecx.

}  // namespace

// 0x00841400, 165 bytes. (session) on the stack; cdecl, bare `ret`. The one
// caller 0x0079E610 never reads eax.
//
// 0x00841411: nothing to do unless +0xC is set.
// 0x00841418..0x0084143E: 0x00844940 on the session, a 0x80-slot table to
//   +0x4, and "INGAME" = 0 into an emptied 0x20-byte text.
// 0x00841443..0x0084148D: in the states 'idle', 'auth', 'acct' and 'skey'
//   a pending 'sele' request is stamped with the text and its first word.
// 0x00841490: +0xC cleared.
void LeaveGame_841400(unsigned char* session) {
    const unsigned cookie = runtime::StackCookie::Capture();
    if (At<int>(session, 0xc) != 0) {
        char text[0x20];
        ::nfs::net::SessionChannelSlots::Allocate(session);
        At<void*>(session, 0x4) =
            ::nfs::Named<LeaveGame841400CreateFn>(&::nfs::sweep49::Create_844340)(0x80);
        text[0] = 0;
        ::nfs::net::ParameterTextEditor::PutInteger(
            text, 0x20, reinterpret_cast<const char*>(NFS_AT(rdata_008C694C)), 0);
        const unsigned state = At<unsigned>(session, 0x8);
        if (state == 0x69646c65u || state == 0x61757468u ||
            state == 0x61636374u || state == 0x736b6579u) {
            if (unsigned* const request = SessionRequestQueue::Enqueue(
                    session, 0x73656c65u, 0, 0)) {
                SessionRequestQueue::StampAndSend(
                    reinterpret_cast<SessionRequestQueue*>(session),
                    0x73656c65u, text, *request);
            }
        }
        At<int>(session, 0xc) = 0;
    }
    runtime::StackCookie::Check(cookie);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00841400, nfs::net::LeaveGame_841400);
NFS_DIAGNOSTIC_CODE(0x00841400, nfs::net::LeaveGame_841400);
