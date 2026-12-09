#include "game/net/parameters/escaped_parameter.h"
#include "game/net/sessions/pending_request_list.h"
#include "game/net/sessions/sessionrecords.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
int FormatLine_83c9b0(char* buffer, int room, const char* format, ...);

}  // namespace nfs::net
namespace nfs::sweep13 {
}  // namespace nfs::sweep13



// QueueSelect, EA library unit 01.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace
// 0x0083C880: cdecl, four words -- puts a named string into a text.
// 0x00793340: thiscall, `ret 0x1c` -- queues a request.

// 0x0079BAC0: cdecl, no words -- the session table (made on first use).
using Table79bc10Fn = char*();

// 0x0083C9B0 with three words: cdecl, variadic -- formats a text.
using Printf79bd50Fn = int(char* text, int capacity, const char* format,
                           ...);

// 0x0079BD50, 140 bytes. Queues the lobby's 'sele' request: a zeroed
// 0x80-byte text gets 'MYGAME=1 STATS=5000 ASYNC=1 MESGS=1 ROOMS=1
// USERSETS=1' (0x008B6FF8, 0x0083C9B0) and, while the session block (+0x1C
// of 0x0079BAC0) is live, its +0x28 under 'USERSET0' (0x008B6FEC,
// 0x0083C880); queued with no callback and 1 last (0x00793340). Answers
// what the queue answered. Thiscall, bare `ret`.
int NFS_THISCALL QueueSelect_79bd50(void* lobby) {
    alignas(8) char text[0x80];
    text[0] = 0;
    ::nfs::FillWords(text + 1, 0u, 0x1fu);
    text[0x7d] = 0;
    text[0x7e] = 0;
    text[0x7f] = 0;
    ::nfs::Named<Printf79bd50Fn>(&::nfs::net::FormatLine_83c9b0)(
        text, 0x80, reinterpret_cast<const char*>(NFS_AT(rdata_008B6FF8)));
    char* const block = ::nfs::CodeAt<Table79bc10Fn>(0x0079bac0u)() + 0x1c;
    auto* const session = reinterpret_cast<SessionRecordPrefix*>(block);
    if (SessionSignedWord(session->field_00) != -1 && block != nullptr) {
        ::nfs::net::PutEscapedParameter(
            text, 0x80, reinterpret_cast<const char*>(NFS_AT(rdata_008B6FEC)),
            &session->field_28);
    }
    return ::nfs::net::PendingRequestList::AllocateAndLink(
        lobby, 0x73656c65u, text, 0u, nullptr, 0u, 0u, 1);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0079bd50, nfs::net::QueueSelect_79bd50);
NFS_DIAGNOSTIC_CODE(0x0079bd50, nfs::net::QueueSelect_79bd50);
