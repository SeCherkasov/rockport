#include "game/net/documents/web_offer_control_text.h"
#include "game/net/parameters/parameter_token_expander.h"
#include "game/string/formatting/formatter.h"
#include "game/net/parameters/parameter_value_reader.h"
#include "game/net/parameters/parameter_lookup.h"
#include "game/net/parameters/parameter_text_editor.h"
#include "game/net/http/http_response_body.h"
#include "game/net/http/http_request.h"
#include "game/memory/byte_memory.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/net/legacy/cweboffer.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"


namespace nfs::net {
}  // namespace nfs::net
namespace nfs::str {
int ParseInt(const char* text, int fallback);
}  // namespace nfs::str
namespace nfs::sweep49 {
char* CaseFind_846040(const char* haystack, const char* needle);
int Ask_855480(void* self, unsigned key);
}  // namespace nfs::sweep49



// 0x00843290 -- one turn of the document fetcher that sits under the online
// parser: the half that talks to the HTTP stream, as against 0x00844150
// (nfs::sweep49::Step_844150), which is the half that talks to the parser and
// which reaches this body as its very first instruction.
//
// The subsystem is `net` and not `unknown`: the object is the one
// nfs::sweep49::Place_8440a0 lays out (`At<void*>(block, 0x1224)` is the stream
// handle it makes with 0x00855020, `At<unsigned>(block, 0x123c)` the state word
// it clears), and every helper this body calls is either the request stream
// (0x00855650, 0x00855480, 0x008559b0, 0x008550f0) or the `\name\value` field
// reader of the online protocol (0x0083A670, 0x0083B210, 0x0083ABC0,
// 0x0083C580).
//
// The object, so far as this body touches it:
//   +0x0000  char*  the document buffer, laid out past the object itself
//   +0x010C  the `$NAME$` table 0x00842780 expands a line against
//   +0x1224  void*  the request stream
//   +0x1228  char*  the write cursor into the document
//   +0x122C  int    how much room is left in front of the cursor
//   +0x1230  char*  where the length of the run being received is written back
//   +0x1234  unsigned  the deadline 0x00844150 measures against
//   +0x123C  int    the state word
//
// The states run 1..5. Two means "a request is in flight", three "the body is
// arriving", four "arrived", five "refused", and one is the single-line form
// where the document is already in the buffer and only has to be measured.
//
// The four-character codes handed to 0x00855480 are written here as the bytes
// lie -- 0x64617461 reads "data" and 0x636f6465 reads "code" -- because that is
// what the disassembler shows.
//
// What state four does is the redirect: `$last`, `$incl` and `$next` are the
// three markers 0x008421C0 finds in the document, and the run between the
// second and the third is rotated to the end of what has been received so that
// it can be read as a set of fields. `URL` out of it is the next address to
// ask for and `TIME` the seconds to add to the deadline; the field is then
// renamed to `UUU` so that the next turn does not find it again. Both names
// are three characters long, which is why the capacity the original hands the
// renamer -- `next - moved`, a difference of two pointers that no longer stand
// in the same place -- never comes into it: 0x0083C580 slides the tail only
// when the two names differ in length.
//
// The original wraps the whole body in a /GS stack cookie -- `mov
// eax,ds:0x906980` into the slot below the frame and `call 0x007D6CB0` before
// the return. We do not reproduce it: the module has no
// __security_check_cookie of its own and the check is not part of what the
// function computes, the same choice as src/game/net/rooms/roomrequests.cpp.
//
// cdecl, one stack argument, bare `ret`; nothing is answered and neither of
// the two exits agrees on what is left in eax.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

void* Offset(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

// The addresses of .rdata literals, taken through a barrier so that GCC does
// not fold one into a neighbour it happens to abut.
inline const char* Text(unsigned address) {
    const char* place = reinterpret_cast<const char*>(address);
    __asm__("" : "+r"(place));
    return place;
}


// 0x00855480 -- cdecl, two stack words. Ours: nfs::sweep49::Ask_855480.
using AskFn = int(void* stream, unsigned key);

// 0x007C6100 -- cdecl, variadic: the game's own sprintf, answering the number
// of characters written. Ours: nfs::::nfs::str::format::PrintfFormatter::PrintBuffer.

// 0x008421C0 -- cdecl, three stack words. Ours:
// CWebOffer::FindMarker.

// 0x00846040 -- cdecl, two stack words. Ours: nfs::sweep49::CaseFind_846040.
using CaseFindFn = char*(const char* haystack, const char* needle);

// 0x007C4840 -- cdecl, three stack words. Ours: ::nfs::memory::Copy; the
// game's own memmove, so overlapping runs are its business and not ours.
using MoveFn = void*(void* destination, const void* source, unsigned bytes);

// 0x0083A670 -- cdecl, two stack words. Ours:
// ::nfs::net::ParameterLookup::Find.

// 0x0083B210 -- cdecl, four stack words. Ours:
// ::nfs::net::ParameterValueReader::Read.

// 0x0083ABC0 -- cdecl, two stack words. Ours: nfs::str::ParseInt.
using ParseIntFn = int(const char* field, int fallback);



constexpr unsigned kTokens = 0x010cu;
constexpr unsigned kCursor = 0x1228u;
constexpr unsigned kState = 0x123cu;

constexpr unsigned kAskData = 0x64617461u;  // "data"
constexpr unsigned kAskCode = 0x636f6465u;  // "code"

constexpr int kLineBytes = 0x100;

}  // namespace

void PumpDocument_843290(void* self) {
    auto* const obj = static_cast<CWebOffer*>(self);
    // State two: a request is in flight. "data" answers whether a body has
    // begun; a refusal there is a refusal outright, and a body that has begun
    // is taken only when "code" says 200.
    if (At<int>(self, kState) == 2) {
        ::nfs::net::HttpRequest::Pump(obj->field_1224);
        const int begun =
            ::nfs::Named<AskFn>(&::nfs::sweep49::Ask_855480)(obj->field_1224,
                                              kAskData);
        if (begun < 0) {
            At<int>(self, kState) = 5;
        } else if (begun > 0) {
            const int code =
                ::nfs::Named<AskFn>(&::nfs::sweep49::Ask_855480)(obj->field_1224,
                                                  kAskCode);
            At<int>(self, kState) = code == 200 ? 3 : 5;
        }
    }

    // State three: the body is arriving, a run at a time, until the stream
    // gives nothing back. The original leaves the loop on anything but a
    // positive count, whether or not the state changed with it.
    while (At<int>(self, kState) == 3) {
        ::nfs::net::HttpRequest::Pump(obj->field_1224);
        const int taken = ::nfs::net::HttpResponseBody::Read(
            obj->field_1224, At<char*>(self, kCursor), 0,
            obj->field_122c);
        if (taken <= 0) {
            if (taken == -1) {
                At<int>(self, kState) = 4;
            } else if (taken < 0) {
                At<int>(self, kState) = 5;
            }
            break;
        }

        int length = taken;
        char* const runLength = obj->field_1230;
        if (runLength == nullptr) {
            // Squeeze the carriage returns out of the run in place. The base
            // is read out of the object on every turn, which is what the
            // original does (`mov eax,[esi+0x1228]` at 0x00843370 stands
            // inside the loop) and what keeps GCC from calling this a move.
            int put = 0;
            for (int take = 0; take < taken; ++take) {
                char* const base = ::nfs::Opaque(At<char*>(self, kCursor));
                const char one = base[take];
                if (one != '\r') {
                    base[put] = one;
                    ++put;
                }
            }
            length = put;
        } else {
            // A run whose length was promised in the document ten bytes in
            // front of the marker: write the promise now that it is known.
            ::nfs::str::format::PrintfFormatter::PrintBuffer(
                runLength - 10, Text(NFS_AT(rdata_008C6BC4)),
                static_cast<int>(At<char*>(self, kCursor) - runLength) +
                    length);
        }

        char* const end = At<char*>(self, kCursor) + length;
        obj->field_122c = obj->field_122c - length;
        At<char*>(self, kCursor) = end;
        *end = '\0';
        if (obj->field_122c < 1) {
            At<int>(self, kState) = 5;
        }
    }

    // State one: the document is already there and only wants measuring.
    if (At<int>(self, kState) == 1) {
        const int length =
            static_cast<int>(::nfs::TextLength(At<const char*>(self, kCursor)));
        At<char*>(self, kCursor) = At<char*>(self, kCursor) + length;
        obj->field_122c = obj->field_122c - length;
        At<int>(self, kState) = 4;
    }

    if (At<int>(self, kState) != 4) {
        return;
    }

    // The redirect. `$last` is only a place to start looking from -- the
    // original steps one past whatever it answers, null included, and gives
    // that to the search for `$incl`.
    char* const last = ::nfs::net::CWebOffer::FindMarker(
            static_cast<::nfs::net::CWebOffer*>(self), obj->field_0, ::nfs::net::WebOfferLast());
    char* const afterLast =
        reinterpret_cast<char*>(reinterpret_cast<unsigned>(last) + 1u);
    char* const included =
        ::nfs::net::CWebOffer::FindMarker(
            static_cast<::nfs::net::CWebOffer*>(self), afterLast,
                                             Text(NFS_AT(rdata_008C6A54)));
    char* const following =
        ::nfs::net::CWebOffer::FindMarker(
            static_cast<::nfs::net::CWebOffer*>(self), included,
                                             Text(NFS_AT(rdata_008C6A64)));
    if (included == nullptr || following == nullptr) {
        return;
    }

    const int span = static_cast<int>(following - included);
    if (span >= obj->field_122c) {
        return;
    }
    if (::nfs::Named<CaseFindFn>(&::nfs::sweep49::CaseFind_846040)(included,
                                               Text(NFS_AT(rdata_008C6BBC))) == nullptr) {
        return;
    }

    // Rotate [included, following) to the far end of what has been received:
    // first out to the cursor, then everything from `following` up to and
    // including the copy slides down into the hole it left.
    ::nfs::memory::Copy(At<char*>(self, kCursor), included,
                                       static_cast<unsigned>(span));
    ::nfs::memory::Copy(
        included, following,
        static_cast<unsigned>(At<char*>(self, kCursor) - included));
    *At<char*>(self, kCursor) = '\0';
    char* const moved = included + (At<char*>(self, kCursor) - following);

    char line[kLineBytes];
    ::nfs::net::ParameterValueReader::Read(
        ::nfs::net::ParameterLookup::Find(moved, Text(NFS_AT(rdata_008C6B80, 0x8))),
        line, kLineBytes, Text(NFS_AT(sharedZeroSentinel)));

    const int seconds = ::nfs::Named<ParseIntFn>(&::nfs::str::ParseInt)(
        ::nfs::net::ParameterLookup::Find(moved, Text(NFS_AT(rdata_008B6D00))), 0);

    ::nfs::net::ParameterTextEditor::Rename(
        moved, static_cast<int>(following - moved), Text(NFS_AT(rdata_008C6B80, 0x8)),
        Text(NFS_AT(rdata_008C6BA8, 0x10)));

    At<int>(self, kState) = 5;
    if (line[0] == '\0') {
        return;
    }
    if (obj->field_122c <= kLineBytes) {
        return;
    }

    // The header of the next run, with its length left as eight zeroes for the
    // loop above to fill in once the run has arrived.
    const int written = ::nfs::str::format::PrintfFormatter::PrintBuffer(
        At<char*>(self, kCursor), Text(NFS_AT(rdata_008C6BA8)));
    char* const head = At<char*>(self, kCursor) + (written + 1);
    obj->field_1230 = head;
    At<char*>(self, kCursor) = head;
    obj->field_122c = obj->field_122c - (written + 1);

    ::nfs::net::ParameterTokenExpander::Expand(
        line, kLineBytes, static_cast<const char*>(Offset(self, kTokens)));

    if (::nfs::net::HttpRequest::Open(obj->field_1224, line, 0) <
        0) {
        return;
    }
    At<int>(self, kState) = 2;
    obj->field_1234 =
        obj->field_1234 + static_cast<unsigned>(seconds * 1000);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00843290, nfs::net::PumpDocument_843290);
NFS_DIAGNOSTIC_CODE(0x00843290, nfs::net::PumpDocument_843290);
