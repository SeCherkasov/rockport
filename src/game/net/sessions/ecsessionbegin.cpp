#include "game/net/platform/network_clock.h"
#include "game/net/parameters/escaped_parameter.h"
#include "game/net/transport/address_lookup_record.h"
#include "game/string/byte_string.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::net {
int Disconnect_848c80(void* session);;
using Disconnect_848c80Fn = int(void* session);;
}  // namespace nfs::net

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// 0x00849200 -- open a lobby session: put the eight things the caller knows
// into the session object, build the login line out of them, make the
// connection and tell whoever asked that it is up.
//
// The subsystem is `net`: the object is the lobby session of
// src/game/net/rooms/roomrequests.cpp -- the session's own name is at +0x6B4 there
// and it is the field this body fills at 0x00849443 -- and the line it builds
// is the `\name\value` text of the EA online protocol.
//
// The object, so far as this body touches it:
//   +0x0008  void*     the connection 0x00856FC0 makes
//   +0x000C  void*     the live link, passed to the network clock
//   +0x0010  int       one once the connection has been announced
//   +0x0014  int       when the connection attempt runs out
//   +0x0018  void*     the third argument, kept as it stands and never
//                       read here
//   +0x0024  char[0x80] the host
//   +0x00A4  int       the timeout in seconds
//   +0x00A8  char[0x80] the credentials
//   +0x0128  char[0x80] the account name
//   +0x01AC  unsigned  a sixteen-bit identifier, made once
//   +0x04E4  int       set to -1 on the way out
//   +0x04E8  char[]    the presence text, published as "PRES"
//   +0x0534  char[]    the product name, published as "PROD"
//   +0x0574  char[]    the version, published as "VERS"
//   +0x05B4  char[0x100] the login line this body builds
//   +0x06B4  char[0x10] the session's own name
//   +0x08E4  void*     the callback's argument
//   +0x08E8  void*     the callback
//
// The credentials come in one of two shapes and the colon is what tells them
// apart. Without one they are a login key: the account name goes out as "USER"
// and the credentials as "LKEY". With one they are `user:secret`: the part in
// front of the colon and the account name are joined into one string -- and
// only if the two together fit in 0x100 bytes, otherwise the join is skipped
// and the head goes out alone -- and that is "USER"; the part behind the colon
// is "LKEY" when it opens with a dollar and "PASS" when it does not.
//
// The name written at +0x6B4 is cut down to what lies between an optional
// leading slash and the next one: the original drops the first character by
// sliding the whole string one byte down (0x0084945A) rather than by moving
// the pointer.
//
// The four-character code 0x636F6E6E is written here as the bytes lie, the way
// the disassembler shows it; read the other way round it is "conn".
//
// The original wraps the body in a /GS stack cookie -- `mov eax,ds:0x906980`
// into the slot below the frame and `call 0x007D6CB0` before the return. We do
// not reproduce it, the same choice as src/game/net/rooms/roomrequests.cpp.
//
// cdecl, eight stack words, bare `ret`, and zero answered on the one way out.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// The addresses of .rdata literals, taken through a barrier so that GCC does
// not fold one into a neighbour it happens to abut.
inline const char* Text(unsigned address) {
    const char* place = reinterpret_cast<const char*>(address);
    __asm__("" : "+r"(place));
    return place;
}

// 0x00848C80 -- cdecl, one stack word: put the session back to nothing. Not
// replaced.
using ResetFn = int (void*);

// 0x00846300 -- cdecl, one stack word: make the session's identifier. Not
// replaced; the original keeps only the low sixteen bits of what it answers
// (`movzx edx,ax` at 0x008492AF).
using MakeIdFn = unsigned(void*);

// 0x007C64E0 -- cdecl, three stack words. Ours: ::nfs::str::bytes::CopyPadded.
// 0x0083A630 -- cdecl, three stack words. Ours:
// nfs::str::bytes::CopyTerminated; note the reversed argument order against the
// one above -- the size comes second here.

// 0x0083C880 -- cdecl, four stack words. Ours: nfs::net::PutEscapedParameter.

// 0x007C97C0 -- cdecl, two stack words. Ours: ::nfs::str::bytes::Find.

// The callback the session was opened with: the session, a block of event
// words and the caller's own argument.
using NotifyFn = void(void* session, void* event, void* context);

constexpr unsigned kConnection = 0x0008u;
constexpr unsigned kLink = 0x000cu;
constexpr unsigned kAnnounced = 0x0010u;
constexpr unsigned kExpiry = 0x0014u;
constexpr unsigned kCarried = 0x0018u;
constexpr unsigned kHost = 0x0024u;
constexpr unsigned kSeconds = 0x00a4u;
constexpr unsigned kCredentials = 0x00a8u;
constexpr unsigned kAccount = 0x0128u;
constexpr unsigned kIdentifier = 0x01acu;
constexpr unsigned kSpent = 0x04e4u;
constexpr unsigned kPresence = 0x04e8u;
constexpr unsigned kProduct = 0x0534u;
constexpr unsigned kVersion = 0x0574u;
constexpr unsigned kLoginLine = 0x05b4u;
constexpr unsigned kOwnName = 0x06b4u;
constexpr unsigned kContext = 0x08e4u;
constexpr unsigned kCallback = 0x08e8u;

constexpr unsigned kEventConnected = 0x636f6e6eu;

constexpr int kLineBytes = 0x100;
constexpr unsigned kFieldBytes = 0x80u;

}  // namespace

int BeginSession_849200(void* session, const char* host, void* carried,
                        int seconds, const char* credentials,
                        const char* account, void* callback, void* context) {
    ::nfs::Named<::nfs::net::Disconnect_848c80Fn>(&::nfs::net::Disconnect_848c80)(session);

    At<void*>(session, kCallback) = callback;
    At<void*>(session, kCarried) = carried;
    At<void*>(session, kContext) = context;
    At<int>(session, kSeconds) = seconds;

    ::nfs::str::bytes::CopyPadded(&At<char>(session, kHost), host,
                                              kFieldBytes);
    ::nfs::str::bytes::CopyPadded(
        &At<char>(session, kCredentials), credentials, kFieldBytes);
    ::nfs::str::bytes::CopyPadded(&At<char>(session, kAccount),
                                              account, kFieldBytes);

    if (At<unsigned>(session, kIdentifier) == 0u) {
        At<unsigned>(session, kIdentifier) =
            ::nfs::CodeAt<MakeIdFn>(0x00846300u)(session) & 0xffffu;
    }

    char* const line = &At<char>(session, kLoginLine);
    line[0] = '\0';
    ::nfs::net::PutEscapedParameter(line, kLineBytes,
                                            Text(NFS_AT(rdata_008B6DC0)),
                                            &At<char>(session, kProduct));
    ::nfs::net::PutEscapedParameter(line, kLineBytes,
                                            Text(NFS_AT(rdata_008B6DA0)),
                                            &At<char>(session, kVersion));
    ::nfs::net::PutEscapedParameter(line, kLineBytes,
                                            Text(NFS_AT(rdata_008C6ED4)),
                                            &At<char>(session, kPresence));

    if (::nfs::str::bytes::Find(credentials, ':') == nullptr) {
        ::nfs::net::PutEscapedParameter(line, kLineBytes,
                                                Text(NFS_AT(rdata_008B68C4)), account);
        ::nfs::net::PutEscapedParameter(line, kLineBytes,
                                                Text(NFS_AT(rdata_0089EBF8)),
                                                credentials);
    } else {
        // A copy of the credentials the split may be written into. The
        // original bounds the copy at 0xFF and terminates the last byte by
        // hand (0x00849359).
        char split[kLineBytes];
        ::nfs::str::bytes::CopyPadded(split, credentials, 0xffu);
        split[kLineBytes - 1] = '\0';

        char* const colon = ::nfs::str::bytes::Find(split, ':');
        if (colon != nullptr) {
            *colon = '\0';
            const char* const secret = colon + 1;

            char joined[kLineBytes];
            ::nfs::str::bytes::CopyTerminated(joined, kLineBytes, split);

            // The join is skipped outright when the two do not fit; what goes
            // out then is the head alone. The comparison is unsigned in the
            // original (`jae` at 0x008493C1).
            const unsigned head = ::nfs::TextLength(joined);
            const unsigned tail = ::nfs::TextLength(account);
            if (head + tail < static_cast<unsigned>(kLineBytes)) {
                // MSVC expanded the append as `rep movsd` over the length plus
                // its terminator, then the byte tail; the block form of
                // src/core/fill.h is that shape. A plain loop here would be
                // handed to memcpy, which the original does not call.
                const unsigned bytes = ::nfs::TextLength(account) + 1u;
                char* const end = joined + ::nfs::TextLength(joined);
                ::nfs::CopyBlock(end, account, bytes);
            }

            ::nfs::net::PutEscapedParameter(line, kLineBytes,
                                                    Text(NFS_AT(rdata_008B68C4)), joined);
            if (secret[0] == '$') {
                ::nfs::net::PutEscapedParameter(
                    line, kLineBytes, Text(NFS_AT(rdata_0089EBF8)), secret + 1);
            } else {
                ::nfs::net::PutEscapedParameter(
                    line, kLineBytes, Text(NFS_AT(rdata_008B6D24)), secret);
            }
        }
    }

    // The session's own name: the account cut down to what lies between an
    // optional leading slash and the next one.
    char* const own = &At<char>(session, kOwnName);
    ::nfs::str::bytes::CopyTerminated(own, 0x10, account);
    if (own[0] == '/') {
        // The slide the original writes out at 0x00849464, kept as a slide:
        // `a[i] = a[i+1]` at -O3 becomes memmove, and the original makes no
        // call here. The barrier on the cursor is what stops that.
        char* scan = own + 1;
        for (;;) {
            scan = ::nfs::Opaque(scan);
            const char one = *scan;
            scan[-1] = one;
            ++scan;
            if (one == '\0') {
                break;
            }
        }
    }
    char* const slash = ::nfs::str::bytes::Find(own, '/');
    if (slash != nullptr) {
        *slash = '\0';
    }

    const char* address = host;
    if (address[0] == '*') {
        ++address;
    }
    const int milliseconds = seconds * 1000;
    At<void*>(session, kConnection) =
        AddressLookupRecord::Create(address, milliseconds);

    if (At<int>(session, kAnnounced) != 1) {
        At<int>(session, kAnnounced) = 1;
        NotifyFn* const notify =
            reinterpret_cast<NotifyFn*>(At<void*>(session, kCallback));
        if (notify != nullptr) {
            // Three of the block's words are written and the rest is whatever
            // the frame held. That is the original's own shape; nothing in the
            // callbacks it reaches is known to read the remainder.
            unsigned event[11];
            At<unsigned>(event, 0x00) = kEventConnected;
            At<unsigned>(event, 0x04) = 1u;
            At<unsigned>(event, 0x08) = 0u;
            At<unsigned>(event, 0x14) = 0u;
            notify(session, event, At<void*>(session, kContext));
        }
    }

    if (seconds > 0) {
        At<int>(session, kExpiry) =
            static_cast<int>(::nfs::net::ReadEndpointClock(At<void*>(session, kLink))) +
            milliseconds;
    } else {
        At<int>(session, kExpiry) = 0;
    }

    At<int>(session, kSpent) = -1;
    return 0;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00849200, nfs::net::BeginSession_849200);
NFS_DIAGNOSTIC_CODE(0x00849200, nfs::net::BeginSession_849200);
