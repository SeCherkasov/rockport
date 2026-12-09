#include "game/net/parameters/parameter_lookup.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::str {
int ParseInt(const char* text, int fallback);
}  // namespace nfs::str



// The "COUNT" field of a parsed document as a number, the same read
// ReadRowTable_852a50 (net/rowtable.cpp) opens with, next to which this
// file belongs.

namespace nfs::net {

// 0x0083A670, the field finder: cdecl, two words (document, name),
// answers the field text or null.
// 0x0083ABC0, ParseInt (string/parseint.cpp): cdecl, two words (text,
// fallback).
using Parse852a30Fn = int(const char* text, int fallback);

// 0x00852A30, 30 bytes. The "COUNT" field (0x008B6EB8) of the document
// parsed as an integer with 0 as the fallback; the answer is the parse's.
// The fallback 0 is pushed before the finder's two words and survives its
// `add esp,8` to become the parse's second word. It follows a jump table;
// no direct caller in the image. Cdecl, bare `ret`.
int ReadDocumentCount_852a30(void* document) {
    const char* const field = ::nfs::net::ParameterLookup::Find(
        reinterpret_cast<const char*>(document), reinterpret_cast<const char*>(NFS_AT(rdata_008B6EB8)));
    return ::nfs::Named<Parse852a30Fn>(&::nfs::str::ParseInt)(field, 0);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00852a30, nfs::net::ReadDocumentCount_852a30);
NFS_DIAGNOSTIC_CODE(0x00852a30, nfs::net::ReadDocumentCount_852a30);
