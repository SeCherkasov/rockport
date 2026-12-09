#include "game/net/parameters/parameter_value_reader.h"
#include "game/net/parameters/parameter_lookup.h"
#include "game/net/parameters/parameter_text_editor.h"
#include "game/net/parameters/escaped_parameter.h"
#include "game/string/byte_string.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {

}  // namespace nfs::net
namespace nfs::str {
int ParseInt(const char* text, int fallback);
}  // namespace nfs::str



// 0x008464A0 -- a 'RECV' line has arrived on the chat link: split the sender
// out of it and hand the result to whoever the session registered.
//
// Subsystem. `net`. The line is the same \name\value text the whole of
// src/game/net reads, taken apart with the same 0x0083A670 / 0x0083B210 /
// 0x0083C880 helpers; the USER field carries a Jabber-shaped address
// "name.tail@domain/resource", and src/game/net/legacy/playerchanged.cpp
// (0x00848F80) cuts the very same field with the very same three
// 0x007C97C0 calls on '@', '/' and '.'. Its one caller, 0x008495F0, is the
// message pump of the chat session -- the 'RECV', 'SEND' and 'BRDC' arms
// stand next to each other there.
//
// Convention. Plain `ret` at 0x00846620, one stack word -- the session, read
// as [esp+0xA0C] behind one push at 0x008464AC -- and the record in ebx,
// which arrives without ever being written: `mov eax,[ebx+0x14]` at
// 0x008464BA is the body's first instruction after the prologue and the 410
// bytes contain no write to the register at all. The caller sets both up
// together at 0x0084991E (`push edi`) and 0x0084991F (`lea ebx,[esp+0x14]`),
// so ebx is an argument and not a value carried through; no C++ convention
// carries it, hence the NFS_TAKE_EBX_CDECL_R thunk of src/core/preserve.h.
//
// The answer is whatever the registered handler left in eax. Declared void
// here because the one caller does not read it -- `add esp,0x4` and then
// `xor ebx,ebx` at 0x00849928 -- which is the question `make retval` asks.
//
// Shape. The line is copied into a 0x800-byte buffer of this frame, USER is
// lifted out of the copy into a 0x100-byte one and then struck out of it, and
// the address is taken apart:
//
//   no '@' at all  the whole USER goes back as USER and nothing else is
//                  written (0x00846621, which jumps into the middle of the
//                  'DOMN' call to borrow its `add esp,0x10`);
//   otherwise      the part in front of '@' is copied aside, cut again at its
//                  first '.', and goes back as USER; the part behind it, cut
//                  at its first '/', goes back as DOMN; and what follows the
//                  '/', when there is one, goes back as RSRC.
//
// Then the record is finished -- the rebuilt line at +0x14, TIME at +0xC,
// 'chat' at +0x00 -- and the session's handler at +0x8D4 is called with the
// session, the record and the context at +0x8D0. The line the record points
// at is this frame's buffer, which is why the call is made here and not left
// to the caller.
//
// The original wraps the body in a /GS stack cookie -- `mov eax,ds:0x906980`
// at 0x008464A6 and `call 0x007D6CB0` before the return. We do not reproduce
// it, the same choice as src/game/net/rooms/roomrequests.cpp and
// src/game/net/accounts/eeloginsteps.cpp.

namespace nfs::net {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

// An address in .rdata taken through an empty asm so that the compiler carries
// the number rather than folding it into something else.
inline const char* Text(unsigned address) {
    const char* place = reinterpret_cast<const char*>(address);
    __asm__("" : "+r"(place));
    return place;
}

// The byte walk at 0x00846530, written so that -O3 cannot fold it into a call
// to the runtime's `strcpy` where the original makes no call at all. The same
// helper src/game/net/legacy/playerchanged.cpp carries for the same reason.
inline void CopyText(void* to, const void* from) {
    void* d = to;
    const void* s = from;
    unsigned char c;
    __asm__ volatile(
        "1: movb (%1),%2\n\t"
        "movb %2,(%0)\n\t"
        "incl %1\n\t"
        "incl %0\n\t"
        "testb %2,%2\n\t"
        "jne 1b"
        : "+r"(d), "+r"(s), "=&q"(c)
        :
        : "memory", "cc");
}

// 0x0083A630 -- cdecl, three stack words. Ours: nfs::str::bytes::CopyTerminated.

// 0x0083A670 -- cdecl, two stack words. Ours:
// ::nfs::net::ParameterLookup::Find.

// 0x0083B210 -- cdecl, four stack words. Ours:
// ::nfs::net::ParameterValueReader::Read.


// 0x0083C880 -- cdecl, four stack words. Ours: nfs::net::PutEscapedParameter.

// 0x0083ABC0 -- cdecl, two stack words. Ours: nfs::str::ParseInt.
using ParseIntFn = int(const char* text, int fallback);

// 0x007C97C0 -- cdecl, two stack words. Ours: ::nfs::str::bytes::Find,
// which is the runtime's strchr.
using FindByteFn = char*(char* text, int character);

// The registered handler: (session, record, context), cdecl, and its answer
// is the body's own.
using DeliverFn = int(void* session, void* record, void* context);

constexpr int kLineBytes = 0x800;
constexpr int kFieldBytes = 0x100;

constexpr unsigned kRecordTag = 0x00u;
constexpr unsigned kRecordTime = 0x0cu;
constexpr unsigned kRecordText = 0x14u;

constexpr unsigned kSessionContext = 0x8d0u;
constexpr unsigned kSessionHandler = 0x8d4u;

constexpr unsigned kTagChat = 0x63686174u;  // 'chat'

constexpr auto kKeyUser = NFS_DATA_LOCATION(rdata_008B68C4);    // "USER"
constexpr auto kKeyDomain = NFS_DATA_LOCATION(rdata_008C6E9C);  // "DOMN"
constexpr auto kKeyResource = NFS_DATA_LOCATION(rdata_008C6E94);  // "RSRC"
constexpr auto kKeyTime = NFS_DATA_LOCATION(rdata_008B6D00);    // "TIME"
constexpr auto kEmpty = NFS_DATA_LOCATION(sharedZeroSentinel);      // ""

void DeliverChatBody(void* record, void* session) {
    char line[kLineBytes];
    char user[kFieldBytes];
    char name[kFieldBytes];

    ::nfs::str::bytes::CopyTerminated(line, kLineBytes,
                                           At<char*>(record, kRecordText));

    ::nfs::net::ParameterValueReader::Read(
        ::nfs::net::ParameterLookup::Find(line, Text(NFS_LOCATION_ADDRESS(kKeyUser))), user,
        kFieldBytes, Text(NFS_LOCATION_ADDRESS(kEmpty)));
    ::nfs::net::ParameterTextEditor::Remove(line, Text(NFS_LOCATION_ADDRESS(kKeyUser)));

    char* const at = ::nfs::str::bytes::Find(user, '@');
    if (at == nullptr) {
        // 0x00846621: no domain to speak of, the whole field goes back as it
        // came.
        ::nfs::net::PutEscapedParameter(line, kLineBytes,
                                                Text(NFS_LOCATION_ADDRESS(kKeyUser)), user);
    } else {
        *at = '\0';

        CopyText(name, user);
        char* const dot = ::nfs::str::bytes::Find(name, '.');
        if (dot != nullptr) {
            *dot = '\0';
        }
        ::nfs::net::PutEscapedParameter(line, kLineBytes,
                                                Text(NFS_LOCATION_ADDRESS(kKeyUser)), name);

        char* const domain = at + 1;
        char* const slash =
            ::nfs::str::bytes::Find(domain, '/');
        if (slash != nullptr) {
            *slash = '\0';
        }
        ::nfs::net::PutEscapedParameter(line, kLineBytes,
                                                Text(NFS_LOCATION_ADDRESS(kKeyDomain)), domain);

        if (slash != nullptr) {
            ::nfs::net::PutEscapedParameter(
                line, kLineBytes, Text(NFS_LOCATION_ADDRESS(kKeyResource)), slash + 1);
        }
    }

    At<char*>(record, kRecordText) = line;
    At<int>(record, kRecordTime) = ::nfs::Named<ParseIntFn>(&::nfs::str::ParseInt)(
        ::nfs::net::ParameterLookup::Find(line, Text(NFS_LOCATION_ADDRESS(kKeyTime))), 0);
    At<unsigned>(record, kRecordTag) = kTagChat;

    At<DeliverFn*>(session, kSessionHandler)(
        session, record, At<void*>(session, kSessionContext));
}

}  // namespace

NFS_TAKE_EBX_CDECL_R(1, void, DeliverChat_8464a0, (void*), DeliverChatBody)

}  // namespace nfs::net

NFS_BIND_CODE(0x008464a0, nfs::net::DeliverChat_8464a0);
NFS_DIAGNOSTIC_CODE(0x008464a0, nfs::net::DeliverChat_8464a0);
