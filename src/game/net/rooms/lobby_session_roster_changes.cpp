#include "game/net/rooms/lobby_session.h"
#include "game/net/rooms/lobby_roster.h"
#include "game/net/containers/network_name_lookup.h"
#include "game/string/byte_string.h"
#include "game/net/containers/record_cell.h"
#include "game/net/parameters/parameter_value_reader.h"
#include "game/net/parameters/parameter_lookup.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.

namespace nfs::net {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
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

// The three field names and the two defaults are the game's own strings, not
// copies of them: the original hands over the address in .rdata and the check
// that every address we reach for is one the original reaches too would not
// find a literal of ours.
inline const char* Text(unsigned address) {
    const char* place = reinterpret_cast<const char*>(address);
    __asm__("" : "+r"(place));
    return place;
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x00848F80 -- one "the player changed" line off the wire.
//
// cdecl, bare `ret`, seven stack arguments -- the caller cleans 0x1C -- of which
// only the first and the last are read: the session and the text of the line.
// The answer is zero, except -2 when the record will not go in.
//
// The name is read out of the USER field and then cut down three times: at the
// first '@', the first '/' and the first '.'. What is left is the plain login,
// and it is copied to the front of a record of 0x11C bytes that stands cleared
// on the stack -- the name at its front, a word of flags at +0xF8.
//
// The CHNG field says what changed, by its first letter alone. 'D' means the
// player is going: the record is handed to 0x008474E0 to be taken out, unless
// the player already carries both of the two marks in +0xF8 of its own record,
// in which case there is nothing to take out and the line is dropped.
//
// Anything else is a change of attributes, and the ATTR field is turned into
// flags. Two of its bits are carried over as they stand, a third moves up four
// places, and all three go into the record. For 'X' and 'A' one more thing
// happens: when the player's own record carries a mark the line does not, the
// record gets the low bit at +0x4 and the player's two marks are cleared -- the
// hand-over from the old state to the new.
int LobbySession::Reconcile(LobbySession* self, LobbyReplyWords words) {
    const char* const line = reinterpret_cast<const char*>(words.word[5]);

    unsigned char record[0x11c];
    char buffer[0x100];

    FillWords(record, 0, 0x47u);

    ::nfs::net::ParameterValueReader::Read(
        ::nfs::net::ParameterLookup::Find(line, Text(NFS_AT(rdata_008B68C4))), buffer, 0xff,
        Text(NFS_AT(sharedZeroSentinel)));

    char* cut = ::nfs::str::bytes::Find(buffer, '@');
    if (cut != nullptr) {
        *cut = 0;
    }
    cut = ::nfs::str::bytes::Find(buffer, '/');
    if (cut != nullptr) {
        *cut = 0;
    }
    cut = ::nfs::str::bytes::Find(buffer, '.');
    if (cut != nullptr) {
        *cut = 0;
    }
    CopyText(record, buffer);

    ::nfs::net::ParameterValueReader::Read(
        ::nfs::net::ParameterLookup::Find(line, Text(NFS_AT(rdata_008C6EB8))), buffer, 0xff,
        Text(NFS_AT(rdata_008C6F0C, 0x8)));
    const char what = buffer[0];

    if (what == 'D') {
        void* const known = self->names;
        if (known != nullptr) {
            void* const held =
                ::nfs::net::NetworkNameTable::FindName(::nfs::net::NetworkNameTable::Borrow(known), reinterpret_cast<const char*>(record));
            if (held != nullptr) {
                void* const player = ::nfs::net::RecordCell::Read(::nfs::net::RecordCell::Borrow(held));
                if (player != nullptr) {
                    const unsigned marks = At<unsigned>(player, 0xf8);
                    if ((marks & 0x10000u) != 0 && (marks & 0x80000u) != 0) {
                        return 0;
                    }
                }
            }
        }
        RetireRosterFlags(self, reinterpret_cast<const char*>(record), 0xc0004u);
        return 0;
    }

    const unsigned told = ::nfs::net::ParameterValueReader::ParseFlagMask(
        ::nfs::net::ParameterLookup::Find(line, Text(NFS_AT(rdata_008B6E64))), 0);
    At<unsigned>(record, 0xf8) |=
        ((told & 0x100000u) << 4) | (told & 0xc0000u);

    if (what == 'X' || what == 'A') {
        void* const known = self->names;
        if (known != nullptr) {
            void* const held =
                ::nfs::net::NetworkNameTable::FindName(::nfs::net::NetworkNameTable::Borrow(known), reinterpret_cast<const char*>(record));
            if (held != nullptr) {
                void* const player = ::nfs::net::RecordCell::Read(::nfs::net::RecordCell::Borrow(held));
                if (player != nullptr) {
                    const unsigned marks = At<unsigned>(player, 0xf8);
                    const unsigned mine = At<unsigned>(record, 0xf8);
                    const bool handing =
                        ((marks & 0x80000u) != 0 && (mine & 0x80000u) == 0) ||
                        ((marks & 0x40000u) != 0 && (mine & 0x40000u) == 0);
                    if (handing) {
                        At<unsigned>(record, 0xf8) = mine | 4u;
                        At<unsigned>(player, 0xf8) &= 0xfff3ffffu;
                    }
                }
            }
        }
    }

    if (MergeRosterRecord(self, LobbyRosterRecord::Borrow(record)) == nullptr) {
        return -2;
    }
    return 0;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00848f80, nfs::net::LobbySession::Reconcile);
NFS_DIAGNOSTIC_CODE(0x00848f80, nfs::net::LobbySession::Reconcile);
