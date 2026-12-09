#include "game/net/link/outgoing_message_stream.h"
#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
}  // namespace nfs::net



// A register-argument front for the link send 0x008521B0 that the room and
// chat requests (net/roomrequests.cpp, net/chatstart.cpp) call directly.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x008521B0 -- send a coded packet on a link: link, four-character code,
// flags, text, length (-1: measure the text). cdecl, five words, answer in
// eax.

// 0x00846290, 19 bytes. Sends `text` under `code` on the session's link
// (+0x0C) with flags 0 and length -1, and hands the send's answer back.
// The text arrives in eax, the session in edx and the code in ecx,
// nothing on the stack, caller cleans: regparm(3). Bare `ret`. No caller
// in the image.
int NFS_REGPARM3 SendText_846290(const char* text, void* session,
                                 unsigned code) {
    return OutgoingMessageStream::Append(
        OutgoingMessageStream::Borrow(At<void*>(session, 0xc)), code, 0, text, -1);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00846290, nfs::net::SendText_846290);
NFS_DIAGNOSTIC_CODE(0x00846290, nfs::net::SendText_846290);
