#include "core/original_data/shared/text_tokens.h"
#include "game/net/original_data/presence_text_records.h"
#include "game/string/byte_string.h"
#include "game/net/rooms/lobby_session.h"
#include "game/net/rooms/lobby_roster.h"
#include "game/net/rooms/presence_codes.h"
#include "game/string/escaped_fields.h"
#include "game/net/parameters/parameter_value_reader.h"
#include "game/net/parameters/parameter_lookup.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::str {
int ParseInt(const char* text, int fallback);
}  // namespace nfs::str

// 0x00846640 -- read one presence message into the roster record it belongs to.
//
// The subsystem is `net`: the record is the one src/game/net/rooms/lobby_session_announce.cpp
// fills from a player line, the message is the `\name\value` text of the EA
// online protocol, and the session it reads the attribute codes out of is the
// one src/game/net/legacy/ecstatusline.cpp publishes them from -- +0x1B0 there is the
// escaped word this body hands to the lookup at 0x008461E0.
//
// The names are the ones an XMPP presence carries and the table at 0x0090D370
// spells the seven values SHOW may take: DISC, CHAT, AWAY, XA, DND, PASS,
// GAME. What is found there goes down as its index, not as its text.
//
// cdecl, three stack words, bare `ret`:
//   the session, the message (its text at +0x14) and the record.
//
// The record, so far as this body touches it:
//   +0x0021  char[0x14] the text the attribute code stands for
//   +0x0035  char[0x50] the name the message came under
//   +0x0085  char[0x29] the title
//   +0x00AE  char[0x40] the extra text, and only while there is a name
//   +0x00F0  int        the EX number carried inside the status text
//   +0x00F4  char       the first letter of the attribute code
//   +0x00F5  char       its second letter
//   +0x00F6  char       the terminator of the pair
//   +0x00F7  char       which of the seven SHOW values arrived
//   +0x00F8  unsigned   the flags: 0x2000 a name is present, 0x1000 the ATTR
//                       field carried 0x400
//
// The answer is one when the CHNG field is zero -- that is, when this is not
// the echo of a change the caller itself made -- and zero otherwise. It is the
// same value down every one of the four ways out.
//
// The original wraps the body in a /GS stack cookie -- `mov eax,ds:0x906980`
// into the slot below the frame and `call 0x007D6CB0` before each return. We do
// not reproduce it, the same choice as src/game/net/rooms/roomrequests.cpp.

// 0x008461E0 takes ebx and edi after three stack words. Use the shared
// family to forward both registers and retain caller cleanup.

namespace nfs::net {
namespace {

// The field names are the game's own strings, not copies: the original hands
// over the address in .rdata, and a literal of ours would be another address
// for the same four letters.
inline const char* Text(unsigned address) {
    const char* place = reinterpret_cast<const char*>(address);
    __asm__("" : "+r"(place));
    return place;
}

// 0x0083A670 -- cdecl, two stack words. Ours: ::nfs::net::ParameterLookup::Find.

// 0x0083B210 -- cdecl, four stack words. Ours: ::nfs::net::ParameterValueReader::Read.

// 0x0083ABC0 -- cdecl, two stack words. Ours: nfs::str::ParseInt_83abc0.
using ReadNumberFn = int(const char*, int);

// 0x0083A630 -- cdecl, three stack words. Ours:
// nfs::str::bytes::CopyTerminated.

// The seven values SHOW may take, in the order the table names them; the index
// is what goes into the record.
constexpr auto kShowNames = NFS_DATA_LOCATION(data_0090D370);
constexpr int kShowCount = 7;

constexpr unsigned kHasName = 0x2000u;
constexpr unsigned kAttrBit = 0x1000u;

// The strings are compared as the original compares them -- byte by byte,
// stopping at the terminator. Written as a call it would be strcmp, and the
// original makes no call here.
inline bool SameText(const char* left, const char* right) {
    const char* a = left;
    const char* b = right;
    for (;;) {
        a = ::nfs::Opaque(a);
        b = ::nfs::Opaque(b);
        const char one = *a;
        if (one != *b) {
            return false;
        }
        if (one == '\0') {
            return true;
        }
        ++a;
        ++b;
    }
}

}  // namespace

// 0x008461E0 -- find the escaped word and the two-letter code in the table at
// 0x009C36EC, copy the text of the record that carries both into the buffer,
// and answer the code word itself, or zero when nothing matched. Ours:
// nfs::net::LookupCode_8461e0. The names are left off the parameters on
// purpose: a naked body reads none of them, and naming them would only make
// the compiler say so.
NFS_PASS_EBX_EDI_CDECL_R(3, int, LookupCode,
                          (int, char*, int, const void*, int), 0x008461e0u)

int LobbySession::ReadPresence(LobbySession* session, const LobbyReplyWords* message,
                               LobbyRosterRecord* record) {
    // Borrow the exact six-word block taken by HandleUserRecord, not a copy.
    const char* const line = reinterpret_cast<const char*>(message->word[5]);

    record->presenceName[0] = 0;
    record->show = 0;
    record->codeFirst = 0;
    record->codeText[0] = 0;

    // SHOW, as one of the seven names the table spells.
    char show[0x40];
    ::nfs::net::ParameterValueReader::Read(
        ::nfs::net::ParameterLookup::Find(line, Text(NFS_AT(showFieldToken))), show,
        0x40, Text(NFS_AT(sharedZeroSentinel)));
    for (int index = 0; index < kShowCount; ++index) {
        const char* const name = ::nfs::OpaqueAt<const char*>(NFS_LOCATION_ADDRESS(kShowNames))[index];
        if (SameText(name, show)) {
            record->show = static_cast<char>(index);
            break;
        }
    }

    // CHNG. The answer of the whole body is whether it came down as zero.
    const int changed = ::nfs::Named<ReadNumberFn>(&::nfs::str::ParseInt)(
        ::nfs::net::ParameterLookup::Find(line, Text(NFS_AT(rdata_008C6EB8))), 0);
    const int answer = changed == 0 ? 1 : 0;

    ::nfs::net::ParameterValueReader::Read(
        ::nfs::net::ParameterLookup::Find(line, Text(NFS_AT(rdata_008C6EB0))),
        record->title, 0x29, Text(NFS_AT(sharedZeroSentinel)));

    const char* const named =
        ::nfs::net::ParameterLookup::Find(line, Text(NFS_AT(rdata_008B6DC0)));
    unsigned flags = record->flags;
    if (named != nullptr) {
        flags |= kHasName;
        record->flags = flags;
        ::nfs::net::ParameterValueReader::Read(
            ::nfs::net::ParameterLookup::Find(line, Text(NFS_AT(rdata_008C6EA8))),
            record->extra, 0x40, Text(NFS_AT(sharedZeroSentinel)));
    } else {
        flags &= ~kHasName;
        record->flags = flags;
        record->extra[0] = 0;
    }

    // STAT is itself a `\name\value` text, and the EX field lives inside it.
    char status[0x100];
    ::nfs::net::ParameterValueReader::Read(
        ::nfs::net::ParameterLookup::Find(line, Text(NFS_AT(rdata_008B6D8C))),
        status, 0x100, Text(NFS_AT(sharedZeroSentinel)));

    record->statusNumber = ::nfs::Named<ReadNumberFn>(&::nfs::str::ParseInt)(
        ::nfs::net::ParameterLookup::Find(status, Text(NFS_AT(rdata_008C6E9C, 0x8))), 0);
    record->flags = record->flags & ~kAttrBit;

    const unsigned told = ::nfs::net::ParameterValueReader::ParseFlagMask(
        ::nfs::net::ParameterLookup::Find(line, Text(NFS_AT(rdata_008B6E64))), 0u);
    record->flags =
        record->flags | ((told & 0x400u) << 2);

    ::nfs::net::ParameterValueReader::Read(named, record->presenceName,
                                           0x50, Text(NFS_AT(sharedZeroSentinel)));

    if (record->presenceName[0] != 0) {
        // A name arrived, so the code is the session's own first one and the
        // text for it comes from the table. What the lookup answers is thrown
        // away here: the two bytes are taken from the session, not from it.
        LookupCode(session->presenceWord, record->codeText,
                   0x14, session->presenceCodes, 1);
        record->codeFirst =
            session->presenceCodes[1];
        record->codeSecond = session->presenceCodes[0];
        record->codeEnd = 0;
        ::nfs::net::ParameterValueReader::Read(named, record->presenceName,
                                               0x50, Text(NFS_AT(sharedZeroSentinel)));
        return answer;
    }

    // No name: the status text is searched for each of the session's codes in
    // turn, and the first one it carries names the record.
    const int word = ::nfs::str::ReadEscapedQuad(
        ::nfs::net::ParameterLookup::Find(status, Text(NFS_AT(presencePKey))), 0);

    // The count is read again each turn, exactly as the original reads it
    // (0x0084693F), because the loop body may have moved it.
    for (int index = 0; index < session->presenceCodeCount; ++index) {
        const char* const stored =
            &session->presenceCodes[static_cast<unsigned>(index) * 2u];

        // The pair is held the other way round in the session, so the name is
        // its second byte first.
        char pair[3];
        pair[0] = stored[1];
        pair[1] = stored[0];
        pair[2] = 0;

        const char* const field =
            ::nfs::net::ParameterLookup::Find(status, pair);
        if (field == nullptr) {
            continue;
        }

        ::nfs::net::ParameterValueReader::Read(field, record->presenceName,
                                               0x50, Text(NFS_AT(sharedZeroSentinel)));
        record->codeFirst = pair[0];
        record->codeSecond = pair[1];
        record->codeEnd = 0;

        // The word the table is searched by. The second byte goes in
        // sign-extended (`movsx ax,cl` at 0x00846972), which for the letters a
        // field name may hold is the same as taking it plain.
        const unsigned short sought = static_cast<unsigned short>(
            (static_cast<unsigned>(static_cast<unsigned char>(pair[0])) << 8) |
            (static_cast<unsigned>(static_cast<short>(
                 static_cast<signed char>(pair[1]))) &
             0xffffu));

        for (const auto* entry = PresenceCodeTable(); entry->word != 0; ++entry) {
            if (entry->word == word && entry->code == sought) {
                ::nfs::str::bytes::CopyTerminated(record->codeText, 0x14, entry->text);
                break;
            }
        }
        break;
    }

    if (record->codeFirst == 0) {
        // Nothing in the status text named a code, so the table is asked for
        // one by the escaped word alone and the pair comes back in the answer.
        const int found =
            LookupCode(word, record->codeText, 0x14,
                       session->presenceCodes,
                       session->presenceCodeCount);
        record->codeSecond = static_cast<char>(found & 0xff);
        record->codeEnd = 0;
        record->codeFirst = static_cast<char>((found >> 8) & 0xff);
    }

    return answer;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00846640, nfs::net::LobbySession::ReadPresence);
NFS_DIAGNOSTIC_CODE(0x00846640, nfs::net::LobbySession::ReadPresence);
