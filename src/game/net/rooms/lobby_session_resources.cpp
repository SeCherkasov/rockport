#include "game/net/rooms/lobby_session.h"
#include "game/runtime/diagnostics/stack_cookie.h"
#include "game/net/rooms/lobby_roster.h"
#include "game/net/parameters/parameter_value_reader.h"
#include "game/net/parameters/parameter_lookup.h"
#include "game/string/byte_string.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::str {
int ParseInt(const char* text, int fallback);
}  // namespace nfs::str

// A presence line of the form `...USER=name@host/...RSRC=...`: the user's
// name goes into the first free one of twenty 0x27-byte slots of the
// session, and the resource is handed to the slot's parser.

namespace nfs::net {

namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x0083A670 -- the value after a name in a line, cdecl (text, name).
// 0x0083ABC0 -- the integer in a text, cdecl (text, fallback).
using UserResource847580IntFn = int(const char* text, int fallback);
// 0x0083B210 -- copy a value, cdecl (value, destination, capacity,
// fallback).
// 0x007C97C0 -- strchr, cdecl.
// 0x007C64E0 -- strncpy, cdecl.
// 0x007D6CB0: the /GS cookie check, the saved word in ecx.

// Cut the text at the first `character`, if there is one.
inline void CutAt_847580(char* text, int character) {
    if (char* const at = ::nfs::str::bytes::Find(text, character)) {
        *at = 0;
    }
}

}  // namespace

// 0x00847580, 344 bytes. Take a presence line: (session, five words it
// does not read, text) on the stack; cdecl, bare `ret`, the one caller
// 0x008495F0 clears seven words.
//
// 0x00847583..0x008475B4: the value after 0x008C6CF4 as an integer (with 0
//   as the fallback) must be 3, or the answer is -1.
// 0x008475BA..0x0084761C: the value after "USER" into a 0x64-byte buffer
//   (the fallback at 0x00890978), cut at '@', then '/', then '.'.
// 0x0084761F..0x00847659: the first of 21 slots at +0x9D0 whose first byte
//   is zero (the original unrolls the scan by three); only the first twenty
//   are taken.
// 0x0084765B..0x008476B1: the name, 0x11 bytes at most, into the slot; the
//   value after "RSRC" into the buffer and to 0x008463F0 with the slot's
//   +0x11 and +0x16.
// The answer is 0 once the kind was 3.
int LobbySession::ParseUserResource(LobbySession* session, LobbyReplyWords words) {
    const char* const text = reinterpret_cast<const char*>(words.word[5]);
    const unsigned cookie = runtime::StackCookie::Capture();
    int answer = -1;
    const char* const kind =
        ::nfs::net::ParameterLookup::Find(
            text, reinterpret_cast<const char*>(NFS_AT(rdata_008C6CE4, 0x10)));
    if (::nfs::Named<UserResource847580IntFn>(&::nfs::str::ParseInt)(kind, 0) == 3) {
        answer = 0;
        char buffer[0x64];
        ::nfs::net::ParameterValueReader::Read(
            ::nfs::net::ParameterLookup::Find(
                text, reinterpret_cast<const char*>(NFS_AT(rdata_008B68C4))),
            buffer, 0x64, reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel)));
        CutAt_847580(buffer, '@');
        CutAt_847580(buffer, '/');
        CutAt_847580(buffer, '.');

        int index = 0;
        while (index < 0x15 && session->userResources[index].name[0] != 0) {
            ++index;
        }
        if (index < 0x14) {
            UserResourceSlot* const slot = &session->userResources[index];
            ::nfs::str::bytes::CopyPadded(
                slot->name, buffer, 0x11);
            ::nfs::net::ParameterValueReader::Read(
                ::nfs::net::ParameterLookup::Find(
                    text, reinterpret_cast<const char*>(NFS_AT(rdata_008C6E94))),
                buffer, 0x64, reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel)));
            LobbyResourceFields::Split(
                reinterpret_cast<char*>(slot->unk_11),
                reinterpret_cast<char*>(slot->unk_16), buffer, 4, 0x10);
        }
    }
    runtime::StackCookie::Check(cookie);
    return answer;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00847580, nfs::net::LobbySession::ParseUserResource);
NFS_DIAGNOSTIC_CODE(0x00847580, nfs::net::LobbySession::ParseUserResource);
