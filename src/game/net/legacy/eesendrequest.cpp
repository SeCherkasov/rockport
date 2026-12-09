#include "core/original_data/shared/text_tokens.h"
#include "game/string/byte_string.h"
#include "game/net/transport/protocol_ascii.h"
#include "game/net/containers/filtered_list.h"
#include "game/net/sessions/channel_record_table.h"
#include "game/net/containers/record_cell.h"
#include "game/net/parameters/parameter_text_editor.h"
#include "game/net/parameters/parameter_value_reader.h"
#include "game/net/parameters/parameter_lookup.h"
#include "game/net/parameters/escaped_parameter.h"
#include "game/net/sessions/session_channel_slots.h"
#include "game/net/sessions/session_request_queue.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::net {
int Field18_83e390(const void* self);;
using Field18_83e390Fn = int(const void* self);;
}  // namespace nfs::net

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
int Encode_852710(char* text, int size, const char* source, const char* key, int keylen, int rounds);
int MergeFields_83c650(char* line, int room, const char* text);

}  // namespace nfs::net
namespace nfs::str {
int ParseInt(const char* text, int fallback);
}  // namespace nfs::str



// 0x008406C0 -- put one four-character request on a session's link.
//
// This is the send half of the exchange src/game/net/accounts/authreply.cpp answers and
// src/game/net/accounts/eeloginsteps.cpp drives: every one of the five login steps ends
// by handing this body the session's link, a four-character code, the message
// text and a handler to call when the reply comes back. That -- and the
// \name\value message format it reads and rewrites through the helpers of
// src/game/net/legacy/paramtext.cpp -- is what puts it in `net`.
//
// Convention. Plain `ret` at 0x0084070F and five stack words: the link at
// [esp+0x3C8] after one push (0x008406CC), the code at [esp+0x3D4] after three
// (0x00840719), the text at [esp+0x3D4] after two (0x00840711), the handler at
// [esp+0x3E0] after four (0x0084072D) and its context at [esp+0x3E4]
// (0x008407C4). Nothing arrives in a register. cdecl.
//
// Shape.
//
//   The head refuses a link whose state word at +0x08 is none of 'idle',
//   'auth', 'acct' or 'skey' (0x008406DD..0x008406F9); the answer is -1.
//
//   'madr' with a handler is answered without sending anything at all, if the
//   roster of channel 1 holds the persona the message names: the reply record
//   is built on the stack and the handler is called with it directly
//   (0x00840807..0x0084085E). Six words, zeroed, the code at +0x08 and the
//   text at +0x10 -- the same record shape 0x00835E00 reads its reply out of.
//   The answer is 0. Anything else falls through.
//
//   0x00840050 makes the request slot; a link with no room for one answers -2
//   (0x008407EE).
//
//   'auth', 'acct' and 'pass' do not send the caller's text. They build their
//   own out of the link's stored line at +0x48 with the caller's appended, and
//   then rewrite PASS in it: verbatim when the link carries no key byte at
//   +0x38, and otherwise as '~' followed by the sixteen key bytes applied to
//   it by 0x00852710. The MASK field goes out only on the verbatim path.
//   From 0x00840974 on, the text that will be sent is this one.
//
//   'snap' reads CHAN out of the text and, for a channel between 5 and 0x16,
//   moves the link to it; then it clears +0x1894 and steps +0x1898.
//
//   'move' looks the NAME of the message up in the roster of channel 0 and, if
//   it is there, sends a copy of the text with IDENT appended -- again
//   repointing what will be sent at the local buffer.
//
//   Everything reaches 0x00840650, which is what actually queues the text, and
//   the answer is the first word of the request slot.
//
// The original wraps the body in a /GS stack cookie: `mov eax,ds:0x906980`
// into the slot below the frame at 0x008406C6 and `call 0x007D6CB0` before
// every return. We do not reproduce it -- the module has no
// __security_check_cookie of its own and the check is not part of what the
// body computes, the same choice as src/game/net/rooms/roomrequests.cpp.

namespace nfs::net {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

char* Offset(void* self, unsigned offset) {
    return reinterpret_cast<char*>(static_cast<unsigned char*>(self) + offset);
}

// An address in .rdata taken through an empty asm so that the compiler carries
// the number rather than folding it into something else.
inline const char* Text(unsigned address) {
    const char* place = reinterpret_cast<const char*>(address);
    __asm__("" : "+r"(place));
    return place;
}

// 0x0083A670 -- cdecl, two stack words. Ours:
// ::nfs::net::ParameterLookup::Find.

// 0x0083B210 -- cdecl, four stack words. Ours:
// ::nfs::net::ParameterValueReader::Read.

// 0x0083ABC0 -- cdecl, two stack words. Ours: nfs::str::ParseInt.
using ParseIntFn = int(const char* text, int fallback);

// 0x0083A630 -- cdecl, three stack words. Ours: nfs::str::bytes::CopyTerminated.

// 0x0083C650 -- cdecl, three stack words, plain `ret` at 0x0083C7D8: append
// the source to what is already in the destination. Ours now:
// nfs::net::MergeFields_83c650 in src/game/net/legacy/mergefieldsformat.cpp,
// three cdecl words on both sides -- CodeAt, not OriginalAt.
using AppendTextFn = int(char* destination, int size, const char* source);

// 0x0083C880 -- cdecl, four stack words. Ours: nfs::net::PutEscapedParameter.

// 0x0083A980 -- cdecl, four stack words. Ours: nfs::net::ParameterTextEditor::PutInteger.

// 0x00844A30 and 0x00844A10 -- cdecl, two stack words, plain `ret` at
// 0x00844A48 and 0x00844A29: the two words of the twenty-byte channel record
// at [link+0x1834] + 20 * channel -- whether the channel is joined, and the
// roster it holds. Ours now: ChannelRecordTable::KeyTable and
// ChannelRecordTable::MemberList in src/game/net/legacy/selectedword.cpp, two
// cdecl words and a word of answer on both sides -- CodeAt, not OriginalAt.

// 0x0083E390 -- cdecl, one stack word, plain `ret` at 0x0083E397: the count at
// +0x18 of a list. Ours now: nfs::net::Field18_83e390 in
// src/game/net/legacy/field18.cpp, one cdecl word on both sides -- CodeAt, not
// OriginalAt.
using CountFn = int(void* list);

// 0x0083E3B0 -- cdecl, two stack words, plain `ret` at 0x0083E3CD: the element
// of a list by index. Ours now: nfs::net::FilteredList::ValueAt in
// src/game/net/legacy/fieldat8cc.cpp, two cdecl words on both sides -- CodeAt, not
// OriginalAt.
using ElementFn = void*(void* list, int index);


// 0x00852710 -- cdecl, six stack words, plain `ret` at 0x0085283F: rewrite the
// text in place under a key of the given length. Destination and source are
// the same buffer at the one call site, which is the original's own doing.
// Ours now: nfs::net::Encode_852710 in src/game/net/legacy/endpoints.cpp, six cdecl
// words on both sides -- CodeAt, not OriginalAt.
using MaskTextFn = int(char* destination, int capacity, const char* source,
                       const char* key, int keyBytes, int blockBytes);


// ChannelRecordTable resolves a roster name to its borrowed record cell.

// The handler the caller registers, called here only on the 'madr' shortcut:
// the link, the reply record and the caller's context, cdecl.
// The three words are shared by callbacks with different result types.
__attribute__((naked, noipa)) void InvokeImmediateReply(
        SessionRequestQueue*, unsigned*, void*, SessionRequestQueue::ReplyTarget) {
    asm volatile(
        "mov 12(%%esp),%%eax\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push 12(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push 12(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call *28(%%esp)\n\t"
        "add $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\tret"
        ::: "memory", "cc");
}

// The field names, as they lie in .rdata.
constexpr auto kKeyPersona = NFS_DATA_LOCATION(rdata_008B6D40);  // "PERS"
constexpr auto kKeyMailAddress = NFS_DATA_LOCATION(rdata_008C68D0);  // "MADDR"
constexpr auto kKeyPass = NFS_DATA_LOCATION(rdata_008B6D24);     // "PASS"
constexpr auto kKeyMask = NFS_DATA_LOCATION(rdata_008C68C8);     // "MASK"
constexpr auto kKeyChannel = NFS_DATA_LOCATION(rdata_008B6E20);  // "CHAN"
constexpr auto kKeyName = NFS_DATA_LOCATION(nameFieldToken);     // "NAME"
constexpr auto kKeyIdent = NFS_DATA_LOCATION(rdata_008B6EB0);    // "IDENT"
constexpr auto kEmpty = NFS_DATA_LOCATION(sharedZeroSentinel);       // ""

// The four-character words, written the way the immediate spells them.
constexpr unsigned kStateIdle = 0x69646c65u;  // 'i','d','l','e'
constexpr unsigned kStateAuth = 0x61757468u;  // 'a','u','t','h'
constexpr unsigned kStateAcct = 0x61636374u;  // 'a','c','c','t'
constexpr unsigned kStateSkey = 0x736b6579u;  // 's','k','e','y'
constexpr unsigned kCodeMadr = 0x6d616472u;   // 'm','a','d','r'
constexpr unsigned kCodeAuth = 0x61757468u;   // 'a','u','t','h'
constexpr unsigned kCodeAcct = 0x61636374u;   // 'a','c','c','t'
constexpr unsigned kCodePass = 0x70617373u;   // 'p','a','s','s'
constexpr unsigned kCodeSnap = 0x736e6170u;   // 's','n','a','p'
constexpr unsigned kCodeMove = 0x6d6f7665u;   // 'm','o','v','e'

// The offsets of the link.
constexpr unsigned kLinkState = 0x08u;      // the four-character state
constexpr unsigned kLinkLine = 0x48u;       // the stored credentials text
constexpr unsigned kLinkKey = 0x38u;        // sixteen bytes, or a zero byte
constexpr unsigned kLinkMask = 0x1844u;     // the number sent as "MASK"
constexpr unsigned kLinkSnapSeen = 0x1894u;
constexpr unsigned kLinkSnapSerial = 0x1898u;

// The offsets of a roster entry.
constexpr unsigned kEntryName = 0x08u;
constexpr unsigned kEntryMailAddress = 0x1e0u;

// The offsets of the reply record the 'madr' shortcut builds.
constexpr unsigned kRecordWords = 6u;
constexpr unsigned kRecordCode = 0x08u;
constexpr unsigned kRecordText = 0x10u;

constexpr int kTextBytes = 0x300;
constexpr int kAddressBytes = 0x80;
constexpr int kPersonaBytes = 0x10;
constexpr int kMemberBytes = 0x24;
constexpr int kPassBytes = 0x1f;
constexpr int kKeyBytes = 0x10;
constexpr int kFirstSnapChannel = 5;
constexpr int kLastSnapChannel = 0x16;

}  // namespace

int SessionRequestQueue::SendRequest(SessionRequestQueue* link, unsigned code,
                                     const char* message, ReplyTarget callback,
                                     void* context) {
    const unsigned state = At<unsigned>(link, kLinkState);
    if (state != kStateIdle && state != kStateAuth && state != kStateAcct &&
        state != kStateSkey) {
        return -1;
    }

    if (code == kCodeMadr && callback != ReplyTarget::None &&
        ::nfs::net::ChannelRecordTable::KeyTable(link, 1) != nullptr) {
        void* const roster =
            ::nfs::net::ChannelRecordTable::MemberList(link, 1);
        const int count = ::nfs::Named<::nfs::net::Field18_83e390Fn>(&::nfs::net::Field18_83e390)(roster);

        char wanted[kPersonaBytes];
        char address[kAddressBytes];
        address[0] = '\0';
        ::nfs::net::ParameterValueReader::Read(
            ::nfs::net::ParameterLookup::Find(message,
                                                    Text(NFS_LOCATION_ADDRESS(kKeyPersona))),
            wanted, kPersonaBytes, Text(NFS_LOCATION_ADDRESS(kEmpty)));

        for (int index = 0; index < count; ++index) {
            void* const entry =
                ::nfs::net::FilteredList::ValueAt(::nfs::net::FilteredList::Borrow(roster), index);
            if (::nfs::net::ProtocolAscii::CompareNameClasses(
                    Offset(entry, kEntryName), wanted) != 0) {
                continue;
            }

            ::nfs::net::PutEscapedParameter(
                address, kAddressBytes, Text(NFS_LOCATION_ADDRESS(kKeyMailAddress)),
                Offset(entry, kEntryMailAddress));

            unsigned record[kRecordWords];
            record[0] = 0u;
            record[1] = 0u;
            record[2] = 0u;
            record[3] = 0u;
            record[4] = 0u;
            record[5] = 0u;
            // The code and the text pointer land in words already written as
            // plain numbers above, so both go through StoreWord: a byte copy
            // the loads below have to see, not an access through a second
            // type at the same address.
            ::nfs::StoreWord(record, kRecordCode, kCodeMadr);
            ::nfs::StoreWord(record, kRecordText,
                             static_cast<const char*>(address));

            InvokeImmediateReply(link, record, context, callback);
            return 0;
        }
    }

    void* const request = SessionRequestQueue::Enqueue(link, code,
        static_cast<unsigned>(callback), reinterpret_cast<unsigned>(context));
    if (request == nullptr) {
        return -2;
    }

    char rebuilt[kTextBytes];
    const char* text = message;

    if (code == kCodeAuth || code == kCodeAcct || code == kCodePass) {
        ::nfs::str::bytes::CopyTerminated(rebuilt, kTextBytes,
                                               Offset(link, kLinkLine));
        ::nfs::Named<AppendTextFn>(&::nfs::net::MergeFields_83c650)(rebuilt, kTextBytes,
                                                     message);

        // pass[0] is the '~' the masked form is prefixed with; the value
        // itself always lands one byte further in, which is why the verbatim
        // path sends pass + 1 and the masked path sends pass.
        char pass[kPassBytes + 1];
        ::nfs::net::ParameterValueReader::Read(
            ::nfs::net::ParameterLookup::Find(rebuilt, Text(NFS_LOCATION_ADDRESS(kKeyPass))),
            pass + 1, kPassBytes, Text(NFS_LOCATION_ADDRESS(kEmpty)));

        if (At<char>(link, kLinkKey) == '\0') {
            ::nfs::net::PutEscapedParameter(
                rebuilt, kTextBytes, Text(NFS_LOCATION_ADDRESS(kKeyPass)), pass + 1);
            ::nfs::net::ParameterTextEditor::PutInteger(rebuilt, kTextBytes,
                                                     Text(NFS_LOCATION_ADDRESS(kKeyMask)),
                                                     At<int>(link, kLinkMask));
        } else {
            pass[0] = '~';
            ::nfs::Named<MaskTextFn>(&::nfs::net::Encode_852710)(
                pass + 1, kPassBytes, pass + 1, Offset(link, kLinkKey),
                kKeyBytes, kKeyBytes);
            ::nfs::net::PutEscapedParameter(rebuilt, kTextBytes,
                                                    Text(NFS_LOCATION_ADDRESS(kKeyPass)), pass);
        }
        text = rebuilt;
    }

    if (code == kCodeSnap) {
        const int channel = ::nfs::Named<ParseIntFn>(&::nfs::str::ParseInt)(
            ::nfs::net::ParameterLookup::Find(text, Text(NFS_LOCATION_ADDRESS(kKeyChannel))),
            0);
        if (channel >= kFirstSnapChannel && channel <= kLastSnapChannel) {
            ::nfs::net::SessionChannelSlots::Clear(link, channel);
        }
        const int serial = At<int>(link, kLinkSnapSerial) + 1;
        At<int>(link, kLinkSnapSeen) = 0;
        At<int>(link, kLinkSnapSerial) = serial;
    } else if (code == kCodeMove &&
               ::nfs::net::ChannelRecordTable::KeyTable(link, 0) != nullptr) {
        char member[kMemberBytes];
        ::nfs::net::ParameterValueReader::Read(
            ::nfs::net::ParameterLookup::Find(text, Text(NFS_LOCATION_ADDRESS(kKeyName))),
            member, kMemberBytes, Text(NFS_LOCATION_ADDRESS(kEmpty)));

        if (member[0] != '\0') {
            void* const roster =
                ::nfs::net::ChannelRecordTable::MemberList(link, 0);
            RecordCell* const slot = ChannelRecordTable::FindByName(link, 0, member);
            if (slot != nullptr) {
                void* const node =
                    ::nfs::net::RecordCell::Read(slot);
                ::nfs::str::bytes::CopyTerminated(rebuilt, kTextBytes,
                                                       text);
                ::nfs::net::ParameterTextEditor::PutInteger(rebuilt, kTextBytes,
                                                         Text(NFS_LOCATION_ADDRESS(kKeyIdent)),
                                                         At<int>(node, 0));
                text = rebuilt;
            }
        }
    }

    SessionRequestQueue::StampAndSend(
        link, code, text, At<unsigned>(request, 0));
    return At<int>(request, 0);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x008406c0, nfs::net::SessionRequestQueue::SendRequest);
NFS_DIAGNOSTIC_CODE(0x008406c0, nfs::net::SessionRequestQueue::SendRequest);
