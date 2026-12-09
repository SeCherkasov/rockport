#include "core/original_data/shared/text_tokens.h"
#include "game/string/byte_string.h"
#include "game/net/sessions/session_request_queue.h"
#include "game/net/parameters/parameter_value_reader.h"
#include "game/net/parameters/parameter_lookup.h"
#include "game/net/parameters/parameter_text_editor.h"
#include "game/net/parameters/escaped_parameter.h"
#include "game/net/parameters/quoted_parameter.h"
#include "game/net/legacy/documentparserprefix.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
const char* FormatSixBytes_83fcf0();
void Answer_835e00(void*, void* message, void* session);

}  // namespace nfs::net
namespace nfs::str {
int ParseInt(const char* text, int fallback);
}  // namespace nfs::str



// 0x00836260 -- one step of the EA Online login exchange.
//
// The session this works on is the same object src/game/net/accounts/authreply.cpp
// answers for: the two files share offset for offset (+0x5C the "a request is
// in flight" word, +0x58 the cursor into the step list at +0x18, +0x5C8 the
// 0x300-byte message text, +0x8E9 and +0x8EA the two flag bytes, +0x18C the
// four-character state). That is what puts this body in `net` and not where
// the address band would suggest: it speaks the same \name\value message
// format as the rest of src/game/net, it sends through 0x008406C0 over the
// link the session keeps at +0x00, and its six callers -- 0x0078FE30,
// 0x00792BF0, 0x00792CA0, 0x00792D70, 0x00792E10, 0x00792EF0 -- are the
// screens of the online login, each of them handing this body its own step
// number and its own completion callback.
//
// Convention. Plain `ret` at 0x00836290 and five stack words read: the
// session at [esp+0x50] after one push (0x00836269), the step at [esp+0x50]
// after two (0x0083626E), the message at [esp+0x60] after five (0x008362BB),
// the callback at [esp+0x64] (0x00836538) and its context at [esp+0x68]
// (0x0083656D). Nothing arrives in a register: `mov ebx,...` and
// `mov esi,...` in the prologue write both before either is read. cdecl.
//
// Shape. The head refuses twice. The step the caller asks for has to be the
// one the session is waiting on -- the word at +0x18 + 4 * cursor -- or the
// answer is -1 (0x00836279); and no request may already be in flight, or the
// answer is -2 (0x00836291). Then one of five branches runs, and each of them
// but the third and the fifth arms +0x5C.
//
//   1  open the link: NAME, PORT and TIME are read out of the message and
//      handed to 0x00841220 with a default timeout of 0x1D4C0 ms. A negative
//      answer from it is the body's only other failure, -1 (0x0083632C).
//   2  authenticate: the whole message is copied into the session's own text
//      at +0x5C8, GTAG is lifted out into +0x390, MULTIPERS is read as a
//      number into the byte at +0x8EA and then struck out of the text, and the
//      MAC field is appended before the text goes out as 'auth'.
//   3  terms of service: TOS is copied across quoted. Only a session whose
//      state word at +0x18C reads 'tosa' sends anything; any other state
//      instead writes step 4 into the step list and returns having sent
//      nothing.
//   4  mail preferences: SPAM copied across quoted, SHARE appended as 1.
//   5  persona: the message becomes the text and 0x008359A0 takes it from
//      there. That one is entered with three registers at once, which is why
//      the call goes through the thunk authreply.cpp already carries.
//
// The tail is shared. Unless the byte at +0x8E9 says 1 and the caller passed
// no callback, the session either remembers the callback, its context and the
// step (+0x74, +0x78, +0x70) or -- when nothing was armed and the cursor still
// points at this very step, that is when the branch sent nothing at all --
// writes -1 into +0x70 to say so. The answer is 0 either way.
//
// The original wraps the body in a /GS stack cookie: `mov eax,ds:0x906980`
// into the slot below the frame at 0x00836263 and `call 0x007D6CB0` before
// every return. We do not reproduce it, the same choice as
// src/game/net/rooms/roomrequests.cpp and src/game/net/legacy/hostlist.cpp -- the module
// has no __security_check_cookie of its own and the check is not part of what
// the body computes.

namespace nfs::net {

// 0x008359A0 through the thunk src/game/net/accounts/authreply.cpp defines for it:
// (capacity, callback, session in esi, text in edi, code in ebx). Declared
// here rather than written a second time -- one thunk, one shape.
void Post(int capacity, const void* callback, void* session, char* text,
          unsigned code);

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

// 0x0083C880 -- cdecl, four stack words. Ours: nfs::net::PutEscapedParameter.

// 0x0083A980 -- cdecl, four stack words. Ours: nfs::net::ParameterTextEditor::PutInteger.


// 0x0083FCF0 -- cdecl, no arguments. Ours: nfs::net::FormatSixBytes_83fcf0.
using SixBytesFn = const char*();

// 0x00841220 -- cdecl, six stack words, plain `ret` at 0x008412B4: open the
// link to a host by name and port with a deadline of at least 0x1388 ms.
// Answers negative on failure. Ours: nfs::net::Open_841220.
using OpenLinkFn = int(void* link, const char* host, int port, void* first,
                       void* second, int timeoutMs);

// The field names, as they lie in .rdata.
constexpr auto kKeyName = NFS_DATA_LOCATION(nameFieldToken);        // "NAME"
constexpr auto kKeyPort = NFS_DATA_LOCATION(rdata_008B6D08);        // "PORT"
constexpr auto kKeyTime = NFS_DATA_LOCATION(rdata_008B6D00);        // "TIME"
constexpr auto kKeyGamerTag = NFS_DATA_LOCATION(rdata_008C6284);    // "GTAG"
constexpr auto kKeyMultiPersona = NFS_DATA_LOCATION(rdata_008B6D18);  // "MULTIPERS"
constexpr auto kKeyMac = NFS_DATA_LOCATION(rdata_008C625C, 0x8);         // "MAC"
constexpr auto kKeyTerms = NFS_DATA_LOCATION(rdata_008B6D24, 0x8);       // "TOS"
constexpr auto kKeySpam = NFS_DATA_LOCATION(rdata_008B6D30);        // "SPAM"
constexpr auto kKeyShare = NFS_DATA_LOCATION(rdata_008C627C);       // "SHARE"
constexpr auto kEmpty = NFS_DATA_LOCATION(sharedZeroSentinel);          // ""

// The four-character words, written the way the immediate spells them.
constexpr unsigned kCodeAuth = 0x61757468u;   // 'a','u','t','h'
constexpr unsigned kCodePers = 0x70657273u;   // 'p','e','r','s'
constexpr unsigned kStateTosa = 0x746f7361u;  // 't','o','s','a'

// The two handlers the session hands out with its requests: the reply to an
// authentication exchange and the reply to a persona exchange. Both are
// registrations, never called by name -- 0x00835E00 is ours
// (src/game/net/accounts/authreply.cpp); the persona reply is the typed parser callback.

// The offsets of the session.
constexpr unsigned kLink = 0x00u;      // the live connection
constexpr unsigned kSteps = 0x18u;     // sixteen words of expected steps
constexpr unsigned kCursor = 0x58u;    // which of them the session waits on
constexpr unsigned kArmed = 0x5cu;     // non-zero while a request is in flight
constexpr unsigned kRequest = 0x6cu;   // the id the last send answered
constexpr unsigned kPendingStep = 0x70u;
constexpr unsigned kPendingCallback = 0x74u;
constexpr unsigned kPendingContext = 0x78u;
constexpr unsigned kState = 0x18cu;    // the four-character state word
constexpr unsigned kGamerTag = 0x390u;  // 0x14 bytes
constexpr unsigned kText = 0x5c8u;      // the 0x300-byte message text
constexpr unsigned kDeviceId = 0x8c8u;  // a string 0x008359A0 sends as "CDEV"
constexpr unsigned kSilent = 0x8e9u;    // the byte the tail tests against 1
constexpr unsigned kMultiPersona = 0x8eau;

constexpr int kTextBytes = 0x300;
constexpr int kNameBytes = 0x40;
constexpr int kGamerTagBytes = 0x14;
constexpr int kDefaultTimeoutMs = 0x1d4c0;
constexpr int kStepLimit = 0xf;

}  // namespace

int RunSessionStep_836260(void* session, int step, const char* message,
                          void* callback, void* context) {
    const int cursor = At<int>(session, kCursor);
    if (At<int>(session, kSteps + 4u * static_cast<unsigned>(cursor)) != step) {
        return -1;
    }
    if (At<int>(session, kArmed) != 0) {
        return -2;
    }

    char* const text = Offset(session, kText);

    if (step == 1) {
        char host[kNameBytes];
        ::nfs::net::ParameterValueReader::Read(
            ::nfs::net::ParameterLookup::Find(message, Text(NFS_LOCATION_ADDRESS(kKeyName))),
            host, kNameBytes, Text(NFS_LOCATION_ADDRESS(kEmpty)));

        const int port = ::nfs::Named<ParseIntFn>(&::nfs::str::ParseInt)(
            ::nfs::net::ParameterLookup::Find(message, Text(NFS_LOCATION_ADDRESS(kKeyPort))),
            0);
        const int timeout = ::nfs::Named<ParseIntFn>(&::nfs::str::ParseInt)(
            ::nfs::net::ParameterLookup::Find(message, Text(NFS_LOCATION_ADDRESS(kKeyTime))),
            kDefaultTimeoutMs);

        if (::nfs::CodeAt<OpenLinkFn>(0x00841220u)(
                At<void*>(session, kLink), host, port, nullptr, nullptr,
                timeout) < 0) {
            return -1;
        }
        At<int>(session, kArmed) = 1;
    } else if (step == 2) {
        ::nfs::str::bytes::CopyTerminated(text, kTextBytes, message);

        ::nfs::net::ParameterValueReader::Read(
            ::nfs::net::ParameterLookup::Find(message,
                                                    Text(NFS_LOCATION_ADDRESS(kKeyGamerTag))),
            Offset(session, kGamerTag), kGamerTagBytes, Text(NFS_LOCATION_ADDRESS(kEmpty)));

        At<unsigned char>(session, kMultiPersona) =
            static_cast<unsigned char>(::nfs::Named<ParseIntFn>(&::nfs::str::ParseInt)(
                ::nfs::net::ParameterLookup::Find(
                    text, Text(NFS_LOCATION_ADDRESS(kKeyMultiPersona))),
                0));
        ::nfs::net::ParameterTextEditor::Remove(text,
                                                  Text(NFS_LOCATION_ADDRESS(kKeyMultiPersona)));

        At<char>(session, kDeviceId) = 0;

        ::nfs::net::PutEscapedParameter(
            text, kTextBytes, Text(NFS_LOCATION_ADDRESS(kKeyMac)),
            ::nfs::Named<SixBytesFn>(&::nfs::net::FormatSixBytes_83fcf0)());

        At<int>(session, kRequest) = SessionRequestQueue::SendRequest(
            At<SessionRequestQueue*>(session, kLink), kCodeAuth, text,
            SessionRequestQueue::ReplyWith(&Answer_835e00), session);
        At<int>(session, kArmed) = 1;
    } else if (step == 3) {
        ::nfs::net::PutQuotedParameter(
            text, kTextBytes, Text(NFS_LOCATION_ADDRESS(kKeyTerms)),
            ::nfs::net::ParameterLookup::Find(message, Text(NFS_LOCATION_ADDRESS(kKeyTerms))));

        if (At<unsigned>(session, kState) == kStateTosa) {
            ::nfs::net::PutEscapedParameter(
                text, kTextBytes, Text(NFS_LOCATION_ADDRESS(kKeyMac)),
                ::nfs::Named<SixBytesFn>(&::nfs::net::FormatSixBytes_83fcf0)());

            At<int>(session, kRequest) = SessionRequestQueue::SendRequest(
                At<SessionRequestQueue*>(session, kLink), kCodeAuth, text,
                SessionRequestQueue::ReplyWith(&Answer_835e00), session);
            At<int>(session, kArmed) = 1;
        } else {
            const int slot = At<int>(session, kCursor);
            if (slot < kStepLimit) {
                At<int>(session,
                        kSteps + 4u * static_cast<unsigned>(slot)) = 4;
            }
        }
    } else if (step == 4) {
        ::nfs::net::PutQuotedParameter(
            text, kTextBytes, Text(NFS_LOCATION_ADDRESS(kKeySpam)),
            ::nfs::net::ParameterLookup::Find(message, Text(NFS_LOCATION_ADDRESS(kKeySpam))));
        ::nfs::net::ParameterTextEditor::PutInteger(text, kTextBytes,
                                                 Text(NFS_LOCATION_ADDRESS(kKeyShare)), 1);
        ::nfs::net::PutEscapedParameter(
            text, kTextBytes, Text(NFS_LOCATION_ADDRESS(kKeyMac)),
            ::nfs::Named<SixBytesFn>(&::nfs::net::FormatSixBytes_83fcf0)());

        At<int>(session, kRequest) = SessionRequestQueue::SendRequest(
            At<SessionRequestQueue*>(session, kLink), kCodeAuth, text,
            SessionRequestQueue::ReplyWith(&Answer_835e00), session);
        At<int>(session, kArmed) = 1;
    } else if (step == 5) {
        ::nfs::str::bytes::CopyTerminated(text, kTextBytes, message);
        Post(kTextBytes, reinterpret_cast<const void*>(&DocumentParserRuntimePrefix::LoadDescription),
             session, text, kCodePers);
    }

    if (At<unsigned char>(session, kSilent) != 1 || callback != nullptr) {
        const int slot = At<int>(session, kCursor);
        if (At<int>(session, kArmed) == 1 ||
            At<int>(session, kSteps + 4u * static_cast<unsigned>(slot)) !=
                step) {
            At<void*>(session, kPendingCallback) = callback;
            At<int>(session, kPendingStep) = step;
            At<void*>(session, kPendingContext) = context;
        } else {
            At<int>(session, kPendingStep) = -1;
        }
    }
    return 0;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00836260, nfs::net::RunSessionStep_836260);
NFS_DIAGNOSTIC_CODE(0x00836260, nfs::net::RunSessionStep_836260);
