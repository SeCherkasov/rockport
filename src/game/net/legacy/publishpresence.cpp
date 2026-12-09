#include "core/original_data/shared/online_mixed_operands.h"
#include "game/net/sessions/session_request_queue.h"
#include "game/runtime/diagnostics/stack_cookie.h"
#include "game/net/parameters/escaped_parameter.h"
#include "game/net/sessions/challenge_replies.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// Publishing the player's presence to the host once the session is up. The
// session arrives in esi, which no calling convention says, so the entry is a
// TAKE thunk.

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

// 0x0083D360, 107 bytes. Only in state 3 or 4 (+0x28): builds a 0x80-byte
// line holding `PERS` (0x008B6D40) with the value at 0x0089B6D8
// (0x0083C880), and sends it under `chal` through the sender at +0x00
// (0x008406C0) with 0x0083D1C0 as the callback for the answer and the
// session as its data. Nobody reads eax afterwards. Session in esi, no stack
// words, cdecl, bare `ret`.

void Publish_83d360Body(void* self) {
    const unsigned cookie = runtime::StackCookie::Capture();
    const int state = At<int>(self, 0x28);
    if (state == 3 || state == 4) {
        char line[0x80];
        line[0] = 0;
        ::nfs::net::PutEscapedParameter(
            line, 0x80, reinterpret_cast<const char*>(NFS_AT(rdata_008B6D40)),
            reinterpret_cast<const char*>(NFS_AT(asteriskToken)));
        SessionRequestQueue::SendRequest(
            At<SessionRequestQueue*>(self, 0x0), 0x6368616cu, line,
            SessionRequestQueue::ReplyWith(&ChallengeReplies::Dispatch), self);
    }
    runtime::StackCookie::Check(cookie);
}

}  // namespace

NFS_TAKE_ESI_CDECL_R(0, void, Publish_83d360, (), Publish_83d360Body)

}  // namespace nfs::net

NFS_BIND_CODE(0x0083d360, nfs::net::Publish_83d360);
NFS_DIAGNOSTIC_CODE(0x0083d360, nfs::net::Publish_83d360);
