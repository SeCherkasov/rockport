#include "game/net/rooms/lobby_session.h"
#include "game/net/rooms/lobby_roster.h"
#include "game/net/containers/network_name_lookup.h"
#include "game/string/byte_string.h"
#include "game/net/containers/record_cell.h"
#include "game/net/parameters/parameter_value_reader.h"
#include "game/net/parameters/parameter_lookup.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
unsigned Retain_83e460(void* self, int raise);;
using Retain_83e460Fn = unsigned(void* self, int raise);;
}  // namespace nfs::net

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.

// 0x00847020, 451 bytes. cdecl -- bare `ret` at 0x008471E2 -- with seven stack
// words: the object, and behind it the six words its one caller, 0x008495F0,
// builds on the stack at 0x0084A600 and pushes as a block. The block's address
// is taken at 0x008470CD and handed on, so it is written here as what it is.
// The caller overwrites eax at 0x00849E12, so nothing is answered.
//
// The name is read out of the sixth word, which is a stretch of named-value
// text: 0x0083A670 finds 'USER' in it and 0x0083B210 copies the value into a
// 0x20-byte buffer. The name is then cut at the first '@', the first '/' and
// the first '.', each through 0x007C97C0 and each only when the character is
// there.
//
// The name looks up a record in the object's own container at +0x8C8, and
// nothing at all happens when it is not there. 0x0083E2E0 turns that into the
// record proper on the holder at +0x8CC, and the record's first 0x11C bytes
// are taken aside word for word before 0x00846640 is let at it.
//
// What 0x00846640 answers picks the number that goes out with the message:
// one means -1, anything else means byte 0xF7 of the record as it stood
// before, read signed.
//
// If those 0x11C bytes are no longer what they were, the holder is told
// (0x0083E460 with one) and the object's own callback at +0x8F4 is called with
// the tag 0x70676574, the number and the cookie at +0x8F8. The comparison is
// the original's `repz cmpsd` over 0x47 words, and the copy is what makes it
// mean anything.
//
// Last, the name pending at +0x8FC -- when there is one -- is compared with
// the name just read, letter for letter as the original spells it out inline;
// on a match bit 0x8000 goes into the record's +0xF8, the same callback is
// called with the tag 0x67696E76, and the pending name is emptied.

namespace nfs::net {

// The six words the caller builds at 0x0084A600 and pushes behind the object.

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// The game's own string, not a copy of it.
const char* Text(unsigned address) {
    const char* place = reinterpret_cast<const char*>(address);
    __asm__("" : "+r"(place));
    return place;
}

// 0x0083A670 -- find a named value in a stretch of text. cdecl, two words.
// 0x0083B210 -- read the value as text. cdecl, four words.
// 0x007C97C0 -- the first character in a string, or nothing. cdecl, two words.
// 0x0083E2E0 -- cdecl, two words.
// 0x00846640 -- cdecl, three words.
// 0x0083E460 -- cdecl, two words.
using TouchFn = unsigned (void* holder, int flag);
// The object's own callback at +0x8F4. cdecl, five words.
using NotifyFn = LobbySession::MemberNotice;

constexpr auto kFallback = NFS_DATA_LOCATION(sharedZeroSentinel);

// The words as they stood, against the words as they stand now: the original's
// `repz cmpsd` at 0x00847117.
bool SameWords(const void* left, const void* right, unsigned count) {
    unsigned char equal;
    __asm__ __volatile__("repz cmpsl\n\tsete %0"
                         : "=q"(equal), "+D"(left), "+S"(right), "+c"(count)
                         :
                         : "cc", "memory");
    return equal != 0u;
}

// The comparison MSVC spelled out at 0x00847170 rather than calling. Written
// as a plain loop it would go to the runtime's strcmp at -O3, where the
// original makes no call at all, so the cursors go through a barrier.
bool SameText(const char* left, const char* right) {
    for (;;) {
        left = ::nfs::Opaque(left);
        right = ::nfs::Opaque(right);
        const char value = *left;
        if (value != *right) {
            return false;
        }
        if (value == '\0') {
            return true;
        }
        ++left;
        ++right;
    }
}

void CutAt(char* text, int character) {
    char* const place = ::nfs::str::bytes::Find(text, character);
    if (place != nullptr) {
        *place = '\0';
    }
}

}  // namespace

void LobbySession::HandleUserRecord(LobbySession* self, LobbyReplyWords words) {
    char name[0x20];
    ::nfs::net::ParameterValueReader::Read(
        ::nfs::net::ParameterLookup::Find(
            reinterpret_cast<const char*>(words.word[5]), Text(NFS_AT(rdata_008B68C4))),
        name,
        static_cast<int>(0x20u),
        static_cast<const char*>(reinterpret_cast<const void*>(NFS_LOCATION_ADDRESS(kFallback))));
    CutAt(name, 0x40);
    CutAt(name, 0x2f);
    CutAt(name, 0x2e);

    void* const found =
        ::nfs::net::NetworkNameTable::FindName(::nfs::net::NetworkNameTable::Borrow(self->names), name);
    if (found == nullptr) {
        return;
    }

    void* const record =
        ::nfs::net::RecordCell::Read(::nfs::net::RecordCell::Borrow(found));

    unsigned held[0x47];
    ::nfs::CopyWords(held, record, 0x47u);

    const int answer = ReadPresence(self, &words, LobbyRosterRecord::Borrow(record));
    const int value =
        answer == 1
            ? -1
            : reinterpret_cast<const signed char*>(held)[0xf7];

    if (!SameWords(record, held, 0x47u)) {
        ::nfs::Named<::nfs::net::Retain_83e460Fn>(&::nfs::net::Retain_83e460)(self->roster, 1);
        NotifyFn* const notify = self->memberNotice;
        if (notify != nullptr) {
            notify(self, record, 0x70676574u, value, self->memberContext);
        }
    }

    char* const pending = self->pendingName;
    if (*pending == '\0') {
        return;
    }
    if (!SameText(pending, name)) {
        return;
    }
    At<unsigned>(record, 0xf8) |= 0x8000u;
    NotifyFn* const notify = self->memberNotice;
    if (notify != nullptr) {
        notify(self, record, 0x67696e76u, 0x8000, self->memberContext);
    }
    *pending = '\0';
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00847020, nfs::net::LobbySession::HandleUserRecord);
NFS_DIAGNOSTIC_CODE(0x00847020, nfs::net::LobbySession::HandleUserRecord);
