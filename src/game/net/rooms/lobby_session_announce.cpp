#include "game/net/rooms/lobby_session.h"
#include "game/net/containers/network_name_lookup.h"
#include "game/string/byte_string.h"
#include "game/net/containers/record_cell.h"
#include "game/net/parameters/parameter_value_reader.h"
#include "game/net/parameters/parameter_lookup.h"
#include "game/net/containers/filtered_list.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
}  // namespace nfs::net
namespace nfs::str {
int ParseInt(const char* text, int fallback);
}  // namespace nfs::str




namespace nfs::net {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

// The field names are the game's own strings, not copies: the original hands
// over the address in .rdata, and a literal of ours would be a different
// address for the same four letters.
inline const char* Text(unsigned address) {
    const char* place = reinterpret_cast<const char*>(address);
    __asm__("" : "+r"(place));
    return place;
}

inline void FillWords(void* place, unsigned value, unsigned count) {
    void* d = place;
    unsigned n = count;
    __asm__ volatile("rep stosl"
                     : "+D"(d), "+c"(n)
                     : "a"(value)
                     : "memory");
}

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

inline unsigned TextLength(const char* text) {
    const char* walk = text;
    while (*walk != 0) {
        ++walk;
    }
    return static_cast<unsigned>(walk - text);
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x00846DC0 -- one "here is a player" line off the wire.
//
// cdecl, bare `ret`, seven stack arguments -- the caller cleans 0x1C -- of
// which the first is the session and the last the text of the line. The five in
// between are read only to be handed on to 0x00846260 as they stand. The answer
// is the number the ID field carried.
//
// The two stores the session keeps are made here if they are not there yet: the
// table of names at +0x8C8 and the table of players at +0x8CC.
//
// The ID says what kind of line this is, and two of its values put a mark on
// the player's word at +0xF8 before anything else is done to it -- 4 for one
// and 0x200 for two.
//
// The name comes out of USER and is cut at the first '@', '/' and '.', the same
// three cuts as 0x00848F80 makes. An empty name is nothing to act on. A name
// with a dot still in it is refused as well, but only when the session's own
// word at +0x20 is clear -- with it set, dotted names are let through.
//
// A name that is not in the table yet gets a record of 0x11C bytes from the
// session's own allocator, cleared, with the name at its front; the record goes
// into the table of players first and into the table of names after, so that
// the name points at something that already stands.
//
// What 0x00846260 makes of the rest of the line is added to the player's word,
// and a player that carries either of the two high marks loses the low one.
int LobbySession::Announce(LobbySession* session, LobbyReplyWords words) {
    const char* const line = reinterpret_cast<const char*>(words.word[5]);
    using ReadNumberFn = int(const char*, int);

    if (session->names == nullptr) {
        session->names =
            ::nfs::net::NetworkNameTable::Create(0x3e8, 0x7d0);
    }
    if (session->roster == nullptr) {
        session->roster =
            ::nfs::net::FilteredList::Create(0x64, 0x64, 0);
    }

    unsigned mark = 0;
    const int answer = ::nfs::Named<ReadNumberFn>(&::nfs::str::ParseInt)(
        ::nfs::net::ParameterLookup::Find(line, Text(NFS_AT(rdata_008C6CE4, 0x10))), 0);
    if (answer == 1) {
        mark = 4;
    } else if (answer == 2) {
        mark = 0x200;
    }

    char name[0x20];
    ::nfs::net::ParameterValueReader::Read(
        ::nfs::net::ParameterLookup::Find(line, Text(NFS_AT(rdata_008B68C4))), name,
        0x20, Text(NFS_AT(sharedZeroSentinel)));

    char* cut = ::nfs::str::bytes::Find(name, '@');
    if (cut != nullptr) {
        *cut = 0;
    }
    cut = ::nfs::str::bytes::Find(name, '/');
    if (cut != nullptr) {
        *cut = 0;
    }
    cut = ::nfs::str::bytes::Find(name, '.');
    if (cut != nullptr) {
        *cut = 0;
    }

    if (TextLength(name) == 0) {
        return answer;
    }
    if (session->allowDottedNames == 0 &&
        ::nfs::str::bytes::Find(name, '.') != nullptr) {
        return answer;
    }

    void* held = ::nfs::net::NetworkNameTable::FindName(::nfs::net::NetworkNameTable::Borrow(session->names), name);
    if (held == nullptr) {
        if (TextLength(name) >= 0x21u) {
            return answer;
        }
        void* const record =
            session->allocate(0x11cu);
        FillWords(record, 0, 0x47u);
        CopyText(record, name);

        held = ::nfs::net::FilteredList::Append(
            static_cast<::nfs::net::FilteredList*>(session->roster), record);
        NetworkNameTable::Insert(NetworkNameTable::Borrow(session->names),
            static_cast<const char*>(record), reinterpret_cast<unsigned>(held));
        if (held == nullptr) {
            return answer;
        }
    }

    void* const player = ::nfs::net::RecordCell::Read(::nfs::net::RecordCell::Borrow(held));
    if (player == nullptr) {
        return answer;
    }

    if (mark != 0) {
        At<unsigned>(player, 0xf8) |= mark;
    }

    const unsigned told = ReadRosterFlags(session, words);
    unsigned flags = At<unsigned>(player, 0xf8) | told;
    At<unsigned>(player, 0xf8) = flags;
    if ((flags & 0x80000u) != 0 || (flags & 0x40000u) != 0) {
        flags &= 0xfffffffbu;
        At<unsigned>(player, 0xf8) = flags;
    }
    return answer;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00846dc0, nfs::net::LobbySession::Announce);
NFS_DIAGNOSTIC_CODE(0x00846dc0, nfs::net::LobbySession::Announce);
