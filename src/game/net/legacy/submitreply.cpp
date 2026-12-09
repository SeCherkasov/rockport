#include "game/frontend/online/lobbygamesessions.h"
#include "core/hook.h"
#include "core/original.h"

// The callback Complete_79dfc0 (net/lib02helpers.cpp) submits with the next
// request: it posts or publishes the target, then passes the reply on to
// the callback that was copied to +0xF8/+0xFC.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// The copied callback at +0xF8, cdecl, two words: the reply and the
// context word from +0xFC.
using Hear79d100Fn = void(void* reply, void* context);

// 0x0079D100, 61 bytes. A reply with a non-zero +0xC has the target post
// its tagged request (0x0079CF20 with two nulls); any other has it publish
// its details unforced (0x00798800). The callback at +0xF8 of the target,
// when there is one, then hears the reply with the word at +0xFC. Cdecl,
// two stack words (reply, target), bare `ret`.
void Reply_79d100(void* reply, void* target) {
    if (At<int>(reply, 0xc) != 0) {
        ::nfs::frontend::LobbyGameSessions::PostTaggedRequestEntry(
            static_cast<::nfs::frontend::LobbyGameSessions*>(target), 0u, 0u);
    } else {
        static_cast<::nfs::frontend::LobbyGameSessions*>(target)->PublishDetails(0u);
    }
    Hear79d100Fn* const hear = At<Hear79d100Fn*>(target, 0xf8);
    if (hear != nullptr) {
        hear(reply, At<void*>(target, 0xfc));
    }
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0079D100, nfs::net::Reply_79d100);
NFS_DIAGNOSTIC_CODE(0x0079D100, nfs::net::Reply_79d100);
