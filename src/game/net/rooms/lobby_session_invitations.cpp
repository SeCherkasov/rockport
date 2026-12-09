#include "game/net/rooms/lobby_session.h"
#include "game/net/containers/network_name_lookup.h"
#include "game/net/containers/record_cell.h"
#include "game/net/parameters/parameter_value_reader.h"
#include "game/net/parameters/parameter_lookup.h"
#include "game/string/byte_string.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.

// 0x00848D60, 532 bytes. cdecl -- bare `ret` at 0x00848DCB, 0x00848EB6 and
// 0x00848F73 -- with seven stack words: the object, and behind it the same
// six-word block the presence handler takes, of which only the sixth is read
// here. The one caller is 0x008495F0.
//
// The block's sixth word is a stretch of named-value text. 'TYPE' is read out
// of it first, and its first letter decides everything; a letter that is not
// 'I', 'R', 'A' or 'D' answers -2 and does nothing else.
//
// 'I' and 'R' then read 'HOST' as the name and 'GSTR' as a short string of
// their own; 'A' and 'D' read 'USER' as the name instead. Either way the name
// is cut at the first '@', the first '/' and the first '.'.
//
// The name finds a record the way net/userrecord.cpp finds one -- 0x00852E60
// in the container at +0x8C8, then dereference the returned cell (0x0083E2E0) -- and
// a name that finds nothing answers -2.
//
// What then happens to the record's flags at +0xF8, and which bit goes out
// with the message:
//
//   'I'  0x400000 goes in, and the short string is copied to +0x108
//   'R'  0x400000 comes out, +0x108 is emptied, and the bit sent is 0x800
//   'A'  8 goes in, and that is the bit sent
//   'D'  0x20000 comes out, and the bit sent is 0x400
//
// The original also spells out a 'G' arm putting 0x8000 in, and a fall-through
// leaving the number at the 9 it starts with; neither can be reached past the
// gate above, and both are kept as they stand.
//
// Last, the object's callback at +0x8F4 -- when there is one -- is called with
// the tag 0x67696E76, that number and the cookie at +0x8F8. The answer is 0.

namespace nfs::net {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

unsigned char* Offset(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

// The game's own string, not a copy of it.
const char* Text(unsigned address) {
    const char* place = reinterpret_cast<const char*>(address);
    __asm__("" : "+r"(place));
    return place;
}

// 0x0083A670 -- cdecl, two words.
// 0x0083B210 -- cdecl, four words.
// 0x007C97C0 -- cdecl, two words.
using FindCharFn = char*(char* text, int character);
// 0x007C64E0 -- cdecl, three words.
using CopyTextFn = char* (char* into, const char* from, unsigned room);
// 0x0083E2E0 -- cdecl, two words.
// The object's callback at +0x8F4. cdecl, five words.
using NotifyFn = LobbySession::MemberNotice;

constexpr auto kFallback = NFS_DATA_LOCATION(sharedZeroSentinel);

void Read(const char* text, const char* key, char* buffer, unsigned room) {
    ::nfs::net::ParameterValueReader::Read(
        ::nfs::net::ParameterLookup::Find(text, key),
        buffer,
        static_cast<int>(room),
        static_cast<const char*>(reinterpret_cast<const void*>(NFS_LOCATION_ADDRESS(kFallback))));
}

void CutAt(char* text, int character) {
    char* const place = ::nfs::str::bytes::Find(text,
                                                               character);
    if (place != nullptr) {
        *place = '\0';
    }
}

}  // namespace

int LobbySession::HandleTypeRecord(LobbySession* self, LobbyReplyWords words) {
    const char* const text = reinterpret_cast<const char*>(words.word[5]);
    unsigned bit = 9u;

    char type[0x1f];
    Read(text, Text(NFS_AT(rdata_008B6F04)), type, 0x1fu);
    const char kind = type[0];
    if (kind != 'I' && kind != 'R' && kind != 'A' && kind != 'D') {
        return -2;
    }

    char name[0x41];
    char extra[0x11];
    extra[0] = '\0';
    if (kind == 'I' || kind == 'R') {
        Read(text, Text(NFS_AT(rdata_008C681C)), name, 0x41u);
        Read(text, Text(NFS_AT(rdata_008C6EFC)), extra, 0x11u);
    } else {
        Read(text, Text(NFS_AT(rdata_008B68C4)), name, 0x41u);
    }

    CutAt(name, 0x40);
    CutAt(name, 0x2f);
    CutAt(name, 0x2e);

    void* const container = self->names;
    if (container == nullptr) {
        return -2;
    }
    void* const found = ::nfs::net::NetworkNameTable::FindName(::nfs::net::NetworkNameTable::Borrow(container), name);
    if (found == nullptr) {
        return -2;
    }
    void* const record =
        ::nfs::net::RecordCell::Read(::nfs::net::RecordCell::Borrow(found));
    if (record == nullptr) {
        return -2;
    }

    if (kind == 'I') {
        bit = 0x400000u;
        At<unsigned>(record, 0xf8) |= bit;
        ::nfs::str::bytes::CopyPadded(
            reinterpret_cast<char*>(Offset(record, 0x108)), extra, 0x11u);
    } else if (kind == 'A') {
        bit = 8u;
        At<unsigned>(record, 0xf8) |= bit;
    } else if (kind == 'D') {
        bit = 0x400u;
        At<unsigned>(record, 0xf8) &= 0xfffdffffu;
    } else if (kind == 'R') {
        bit = 0x800u;
        const unsigned flags = At<unsigned>(record, 0xf8) & 0xffbfffffu;
        At<unsigned char>(record, 0x108) = 0u;
        At<unsigned>(record, 0xf8) = flags;
    } else if (kind == 'G') {
        // 0x00848F2D. Past the gate above this cannot be reached.
        bit = 0x8000u;
        At<unsigned>(record, 0xf8) |= bit;
    }

    NotifyFn* const notify = self->memberNotice;
    if (notify != nullptr) {
        notify(self, record, 0x67696e76u, bit, self->memberContext);
    }
    return 0;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00848d60, nfs::net::LobbySession::HandleTypeRecord);
NFS_DIAGNOSTIC_CODE(0x00848d60, nfs::net::LobbySession::HandleTypeRecord);
